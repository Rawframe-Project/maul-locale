// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Sirac Ozmen
//
// The canonical closure's pieces (collation_closure.h).

#include "collation_closure.h"

#include "table_gen.h"

#include "maul-unicode/normalize.h"
#include "maul-unicode/properties.h"

#include <stdlib.h>
#include <string.h>

enum
{
    codePoints = 0x110000,
    hangulFirst = 0xAC00,
    hangulLast = 0xD7A3,
};

// A code point's NFD in out; its length, 0 when it cannot be had.
static uint32_t Nfd(uint32_t c, uint32_t out[MUNI_MAX_DECOMPOSITION])
{
    size_t n = 0;
    return muniGetDecomposition(c, muni_nfd, out, MUNI_MAX_DECOMPOSITION, &n) == muni_success
               ? (uint32_t)n
               : 0;
}

static int ByFirst(const void* a, const void* b)
{
    const CollationComposite* x = a;
    const CollationComposite* y = b;
    if (x->nfd[0] != y->nfd[0])
    {
        return x->nfd[0] < y->nfd[0] ? -1 : 1;
    }
    return x->codePoint < y->codePoint ? -1 : x->codePoint > y->codePoint;
}

int CollationClosureInit(CollationClosure* c)
{
    *c = (CollationClosure){0};
    size_t capacity = 0;
    for (uint32_t cp = 0; cp < codePoints; cp++)
    {
        if ((cp >= hangulFirst && cp <= hangulLast) || (cp >= 0xD800 && cp <= 0xDFFF))
        {
            continue;
        }
        uint32_t nfd[MUNI_MAX_DECOMPOSITION];
        uint32_t n = Nfd(cp, nfd);
        if (n == 0 || n > closureMaxDecomposition)
        {
            CollationClosureFree(c);
            return 0;
        }
        if (n == 1 && nfd[0] == cp)
        {
            continue;
        }
        if (c->count == capacity)
        {
            capacity = capacity == 0 ? 4096 : 2 * capacity;
            CollationComposite* grown = realloc(c->composites, capacity * sizeof *grown);
            if (grown == nullptr)
            {
                CollationClosureFree(c);
                return 0;
            }
            c->composites = grown;
        }
        CollationComposite* k = &c->composites[c->count++];
        *k = (CollationComposite){.codePoint = cp, .length = n};
        memcpy(k->nfd, nfd, n * sizeof *nfd);
    }
    GenSort(c->composites, c->count, sizeof *c->composites, ByFirst);
    return 1;
}

void CollationClosureFree(CollationClosure* c)
{
    free(c->composites);
    *c = (CollationClosure){0};
}

size_t CollationClosureStarting(const CollationClosure* c, uint32_t codePoint, size_t* firstOut)
{
    size_t low = 0;
    size_t high = c->count;
    while (low < high)
    {
        size_t mid = low + (high - low) / 2;
        if (c->composites[mid].nfd[0] < codePoint)
        {
            low = mid + 1;
        }
        else
        {
            high = mid;
        }
    }
    size_t end = low;
    while (end < c->count && c->composites[end].nfd[0] == codePoint)
    {
        end++;
    }
    *firstOut = low;
    return end - low;
}

typedef struct Cutting
{
    const CollationClosure* closure;
    const uint32_t* nfd;
    uint32_t length;
    uint32_t* out;
    uint32_t outLength;
    CollationVisit visit;
    void* context;
} Cutting;

// The ways to cut nfd[at, length) into code points' NFDs, after out;
// changed when a piece so far is a composite.
static int Cut(Cutting* w, uint32_t at, bool changed)
{
    if (at == w->length)
    {
        return !changed || w->visit(w->context, w->out, w->outLength);
    }
    w->out[w->outLength++] = w->nfd[at];
    int ok = Cut(w, at + 1, changed);
    w->outLength--;
    size_t first = 0;
    size_t count = CollationClosureStarting(w->closure, w->nfd[at], &first);
    for (size_t i = first; ok && i < first + count; i++)
    {
        const CollationComposite* k = &w->closure->composites[i];
        if (k->length <= w->length - at &&
            memcmp(k->nfd, w->nfd + at, k->length * sizeof *k->nfd) == 0)
        {
            w->out[w->outLength++] = k->codePoint;
            ok = Cut(w, at + k->length, true);
            w->outLength--;
        }
    }
    return ok;
}

int CollationClosureVariants(const CollationClosure* c, const uint32_t* nfd, uint32_t length,
                             CollationVisit visit, void* context)
{
    if (length == 0)
    {
        return 1;
    }
    Cutting w = {
        .closure = c,
        .nfd = nfd,
        .length = length,
        .out = malloc(length * sizeof(uint32_t)),
        .visit = visit,
        .context = context,
    };
    if (w.out == nullptr)
    {
        return 0;
    }
    int ok = Cut(&w, 0, false);
    free(w.out);
    return ok;
}

uint8_t CollationLccc(uint32_t codePoint)
{
    uint32_t nfd[MUNI_MAX_DECOMPOSITION];
    return Nfd(codePoint, nfd) == 0 ? 0 : muniGetCombiningClass(nfd[0]);
}

uint8_t CollationTccc(uint32_t codePoint)
{
    uint32_t nfd[MUNI_MAX_DECOMPOSITION];
    uint32_t n = Nfd(codePoint, nfd);
    return n == 0 ? 0 : muniGetCombiningClass(nfd[n - 1]);
}

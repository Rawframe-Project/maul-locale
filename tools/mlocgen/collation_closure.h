// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Sirac Ozmen
//
// What the canonical closure of collation data is made from, out of Maul
// Unicode's decompositions, as ICU4C's CollationBuilder takes it from
// CanonicalIterator and Normalizer2Impl:
// - the composites: every code point whose NFD is not itself (ICU's
//   [:NFD_QC=N:]), Hangul syllables left out, since the runtime splits
//   those into jamo itself;
// - the FCD strings canonically equal to an NFD string (CanonicalIterator's
//   strings that ICU's ignoreString keeps). A string is FCD when the NFDs
//   of its code points, joined, are already NFD, so these are exactly the
//   ways to cut the NFD string into pieces that are each one code point's
//   NFD;
// - a code point's first and last combining classes (ICU's lccc and
//   tccc, the two bytes of its FCD16 value): those of the first and last
//   code points of its NFD.

#ifndef MLOCGEN_COLLATION_CLOSURE_H
#define MLOCGEN_COLLATION_CLOSURE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum
{
    // The longest canonical decomposition of one code point.
    closureMaxDecomposition = 4,
};

typedef struct CollationComposite
{
    uint32_t codePoint;
    uint32_t nfd[closureMaxDecomposition];
    uint32_t length;
} CollationComposite;

// The composites, sorted by the first code point of their NFD, then by
// code point.
typedef struct CollationClosure
{
    CollationComposite* composites;
    size_t count;
} CollationClosure;

// Gathers the composites; 0 when out of memory.
int CollationClosureInit(CollationClosure* c);

void CollationClosureFree(CollationClosure* c);

// The composites whose NFD starts with a code point (ICU's canonical
// start set): composites[*firstOut, *firstOut + count), the count
// returned.
size_t CollationClosureStarting(const CollationClosure* c, uint32_t codePoint, size_t* firstOut);

// Called with each string; nonzero to go on.
typedef int (*CollationVisit)(void* context, const uint32_t* text, uint32_t length);

// Calls visit with every FCD string canonically equal to an NFD string
// but the string itself, none holding a Hangul syllable; 0 as soon as a
// call returns 0.
int CollationClosureVariants(const CollationClosure* c, const uint32_t* nfd, uint32_t length,
                             CollationVisit visit, void* context);

// A code point's first and last combining classes.
uint8_t CollationLccc(uint32_t codePoint);
uint8_t CollationTccc(uint32_t codePoint);

#endif

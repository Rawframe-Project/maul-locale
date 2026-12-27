// SPDX-License-Identifier: MIT AND Unicode-3.0 AND ICU
// Copyright (c) 2026 Sirac Ozmen
// © 2016 and later: Unicode, Inc. and others
// Copyright (c) 2012-2014, International Business Machines Corporation and others
//
// Follows ICU4C's utf8collationiterator.cpp: the steps that find a segment
// and decide whether it is normalized. Changed: written again in C; ours
// are the stream over both encodings, the NFD and Hangul's jamo.

#include "fcd_stream.h"

#include "invariant.h"

enum
{
    hangulFirst = 0xAC00,
    hangulEnd = 0xD7A4,
    hanFirst = 0x3400,
    hanEnd = 0xA000,
};

void mlocFcdStartText(FcdStream* s, NfdText text)
{
    s->text = text;
    s->at = 0;
    s->limit = 0;
    s->segmentStart = 0;
    s->normalized = false;
    s->givenFirst = false;
    s->checked = false;
    s->jamoNext = 0;
    s->jamoCount = 0;
}

// Whether a code point's classes are both 0 and it is its own NFD or
// Hangul (split apart): ASCII, Han, Hangul.
MLOC_NODISCARD static bool Inert(uint32_t c)
{
    return c < 0xC0 || (c >= hanFirst && c < hanEnd) || (c >= hangulFirst && c < hangulEnd);
}

// A code point's first and last combining classes; its NFD in d, its
// count returned.
static uint32_t Classes(uint32_t c, uint32_t* d, uint8_t* lead, uint8_t* trail)
{
    if (Inert(c))
    {
        d[0] = c;
        *lead = 0;
        *trail = 0;
        return 1;
    }
    return mlocNfdDecompose(c, d, lead, trail);
}

// A code point's first combining class: 0 below U+0300.
static uint8_t Lead(uint32_t c)
{
    if (c < 0x300 || Inert(c))
    {
        return 0;
    }
    uint32_t d[nfdMaxDecomposition];
    uint8_t lead = 0;
    uint8_t trail = 0;
    (void)mlocNfdDecompose(c, d, &lead, &trail);
    return lead;
}

// The code point at a byte or unit, ASCII and units outside the
// surrogates read in place.
static inline uint32_t DecodeAt(NfdText t, size_t at, size_t* size)
{
    if (t.bytes != nullptr ? t.bytes[at] < 0x80 : (t.units[at] & 0xF800) != 0xD800)
    {
        *size = 1;
        return t.bytes != nullptr ? t.bytes[at] : t.units[at];
    }
    return mlocNfdDecodeAt(t, at, size);
}

// The Tibetan composite vowels ICU4C's CollationFCD never takes as FCD:
// lccc 129 and tccc 130 or 132.
MLOC_NODISCARD static bool Tibetan(uint32_t c)
{
    return c == 0x0F73 || c == 0x0F75 || c == 0x0F81;
}

static NfdText Range(NfdText t, size_t start, size_t end)
{
    return t.units != nullptr ? mlocNfdUtf16(t.units + start, end - start)
                              : mlocNfdUtf8(t.bytes + start, end - start);
}

// ICU4C's nextSegment: from a code point whose tccc meets a following
// lccc, the segment to the next boundary, checked; normalized from its
// start to the next code point with lccc 0 when it is not FCD.
static void Segment(FcdStream* s, size_t start)
{
    size_t pos = start;
    uint8_t previous = 0;
    for (;;)
    {
        size_t from = pos;
        size_t size = 0;
        uint32_t c = mlocNfdDecodeAt(s->text, pos, &size);
        uint32_t d[nfdMaxDecomposition];
        uint8_t lead = 0;
        uint8_t trail = 0;
        (void)Classes(c, d, &lead, &trail);
        if (lead == 0 && from != start)
        {
            pos = from;
            break;
        }
        pos += size;
        if (lead != 0 && (previous > lead || Tibetan(c)))
        {
            while (pos < s->text.length)
            {
                uint32_t next = mlocNfdDecodeAt(s->text, pos, &size);
                if (Lead(next) == 0)
                {
                    break;
                }
                pos += size;
            }
            mlocNfdStartText(&s->nfd, Range(s->text, start, pos));
            s->segmentStart = start;
            s->limit = pos;
            s->normalized = true;
            s->givenFirst = false;
            return;
        }
        previous = trail;
        if (pos == s->text.length || previous == 0)
        {
            break;
        }
    }
    s->at = start;
    s->limit = pos;
    s->checked = true;
}

// A syllable's jamo, split as NFD splits it: the first returned, from
// its start; the rest kept, from its end.
static uint32_t Syllable(FcdStream* s, uint32_t c, size_t size)
{
    uint32_t index = c - hangulFirst;
    uint32_t t = index % 28;
    s->at += size;
    s->jamo[0] = 0x1161 + index % 588 / 28;
    s->jamo[1] = 0x11A7 + t;
    s->jamoNext = 0;
    s->jamoCount = t == 0 ? 1 : 2;
    s->jamoEnd = (uint32_t)s->at;
    return 0x1100 + index / 588;
}

// A code point's classes, and whether a segment check starts at it: its
// last class meets a following first class, or it is a Tibetan composite
// vowel. Below U+0300 the first class is 0, and the last matters only
// before a code point whose first class is not: the iterator reads a last
// class only of a code point whose first one is not 0.
MLOC_NODISCARD static bool Check(const FcdStream* s, uint32_t c, size_t start, size_t size,
                                 uint8_t* lead, uint8_t* trail)
{
    uint32_t d[nfdMaxDecomposition];
    if (c >= 0x300 && !Inert(c))
    {
        (void)mlocNfdDecompose(c, d, lead, trail);
    }
    if (s->checked || Inert(c) || (c >= 0x300 && *trail == 0))
    {
        return false;
    }
    size_t nextSize = 0;
    bool check = Tibetan(c) || (start + size < s->text.length &&
                                Lead(DecodeAt(s->text, start + size, &nextSize)) != 0);
    if (check && c < 0x300)
    {
        (void)mlocNfdDecompose(c, d, lead, trail);
        check = *trail != 0;
    }
    return check;
}

bool mlocFcdRead(FcdStream* s, uint32_t* codePointOut, uint8_t* leadOut, uint8_t* trailOut,
                 uint32_t* fromOut)
{
    for (;;)
    {
        if (s->normalized)
        {
            uint8_t k = 0;
            uint32_t from = 0;
            if (mlocNfdNextFrom(&s->nfd, codePointOut, &k, &from))
            {
                *leadOut = k;
                *trailOut = k;
                *fromOut = (uint32_t)(s->givenFirst ? s->limit : s->segmentStart);
                s->givenFirst = true;
                return true;
            }
            s->normalized = false;
            s->at = s->limit;
            continue;
        }
        if (s->at >= s->text.length)
        {
            return false;
        }
        size_t start = s->at;
        size_t size = 0;
        uint32_t c = DecodeAt(s->text, start, &size);
        *fromOut = (uint32_t)start;
        *leadOut = 0;
        *trailOut = 0;
        if (c >= hangulFirst && c < hangulEnd)
        {
            *codePointOut = Syllable(s, c, size);
            return true;
        }
        if (s->checked && start >= s->limit)
        {
            s->checked = false;
        }
        if (Check(s, c, start, size, leadOut, trailOut))
        {
            Segment(s, start);
            continue;
        }
        s->at += size;
        *codePointOut = c;
        return true;
    }
}

uint32_t mlocFcdPeekFrom(const FcdStream* s)
{
    if (s->jamoNext < s->jamoCount)
    {
        return s->jamoEnd;
    }
    if (s->normalized)
    {
        return (uint32_t)(s->givenFirst ? s->limit : s->segmentStart);
    }
    return (uint32_t)s->at;
}

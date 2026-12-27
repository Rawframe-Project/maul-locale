// SPDX-License-Identifier: MIT AND Unicode-3.0 AND ICU
// Copyright (c) 2026 Sirac Ozmen
// © 2016 and later: Unicode, Inc. and others
// Copyright (c) 2012-2014, International Business Machines Corporation and others
//
// UTF-8 or UTF-16 text read for collation as ICU4C's FCD iterators read
// it (FCDUTF8CollationIterator and FCDUTF16CollationIterator, forward):
// text that is already FCD is given as it is, a code point at a time,
// with its first and last combining classes (lccc and tccc); a segment
// that is not, from a code point whose tccc meets a following lccc
// above it (or a Tibetan composite vowel) to the next code point with
// lccc 0, is given as its NFD through the NFD stream, which bounds no run
// of marks. Hangul syllables are given as their jamo. The collation data
// holds the canonical closure, so that both read alike.
//
// Where each code point comes from in the source, as ICU4C's offsets
// place it: a code point given as it is, its own start (a syllable's
// later jamo, its end); in a normalized segment, the first code point
// the segment's start and the rest its end.
//
// Follows ICU4C's utf8collationiterator.cpp: the steps that find a segment
// and decide whether it is normalized. Changed: written again in C; ours
// are the stream over both encodings, the NFD and Hangul's jamo.

#ifndef MLOC_SRC_FCD_STREAM_H
#define MLOC_SRC_FCD_STREAM_H

#include "nfd_stream.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct FcdStream
{
    NfdText text;
    // The next byte or unit to read, outside a normalized segment.
    size_t at;
    // The end of the segment being given: checked (given as it is) or
    // normalized; 0 for none.
    size_t limit;
    // The start of the normalized segment and whether its first code
    // point is given yet.
    size_t segmentStart;
    bool normalized;
    bool givenFirst;
    bool checked;
    // A Hangul syllable's jamo still to give, and where it starts and
    // ends.
    uint8_t jamoNext;
    uint8_t jamoCount;
    uint32_t jamo[3];
    uint32_t jamoFrom;
    uint32_t jamoEnd;
    NfdStream nfd;
} FcdStream;

void mlocFcdStartText(FcdStream* s, NfdText text);

// mlocFcdNextFrom past its quick cases (no jamo waiting).
MLOC_NODISCARD bool mlocFcdRead(FcdStream* s, uint32_t* codePointOut, uint8_t* leadOut,
                                uint8_t* trailOut, uint32_t* fromOut);

// The next code point, its first and last combining classes and where
// in the source it comes from (offsets modulo 2^32); false at the end. A
// syllable's jamo and an ASCII byte outside a normalized segment are read
// in place: both have both classes 0, and no checked segment holds a code
// point whose first class is 0 past its first.
MLOC_NODISCARD static inline bool mlocFcdNextFrom(FcdStream* s, uint32_t* codePointOut,
                                                  uint8_t* leadOut, uint8_t* trailOut,
                                                  uint32_t* fromOut)
{
    if (s->jamoNext < s->jamoCount)
    {
        *codePointOut = s->jamo[s->jamoNext++];
        *leadOut = 0;
        *trailOut = 0;
        *fromOut = s->jamoEnd;
        return true;
    }
    if (!s->normalized && s->text.bytes != nullptr && s->at < s->text.length)
    {
        const uint8_t* b = s->text.bytes + s->at;
        if (b[0] < 0x80)
        {
            *codePointOut = b[0];
            *leadOut = 0;
            *trailOut = 0;
            *fromOut = (uint32_t)s->at++;
            return true;
        }
        // A Hangul syllable (U+AC00 to U+D7A3, lead bytes EA to ED): its
        // jamo, split as NFD splits it, the first from its start and the
        // rest from its end.
        if (b[0] - 0xEAu < 4 && s->text.length - s->at >= 3 && (b[1] & 0xC0) == 0x80 &&
            (b[2] & 0xC0) == 0x80)
        {
            uint32_t c = (uint32_t)(b[0] & 0x0F) << 12 | (uint32_t)(b[1] & 0x3F) << 6 |
                         (uint32_t)(b[2] & 0x3F);
            if (c - 0xAC00u < 11172)
            {
                uint32_t index = c - 0xAC00;
                uint32_t t = index % 28;
                *fromOut = (uint32_t)s->at;
                s->at += 3;
                s->jamo[0] = 0x1161 + index % 588 / 28;
                s->jamo[1] = 0x11A7 + t;
                s->jamoNext = 0;
                s->jamoCount = t == 0 ? 1 : 2;
                s->jamoEnd = (uint32_t)s->at;
                *codePointOut = 0x1100 + index / 588;
                *leadOut = 0;
                *trailOut = 0;
                return true;
            }
        }
    }
    return mlocFcdRead(s, codePointOut, leadOut, trailOut, fromOut);
}

// Where the next code point comes from, without reading it; the text's
// length at its end.
uint32_t mlocFcdPeekFrom(const FcdStream* s);

#endif

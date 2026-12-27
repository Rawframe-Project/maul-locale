// SPDX-License-Identifier: MIT AND Unicode-3.0 AND ICU
// Copyright (c) 2026 Sirac Ozmen
// © 2016 and later: Unicode, Inc. and others
// Copyright (c) 2013-2015, International Business Machines Corporation and others
//
// The fast Latin compare: ICU4C's CollationFastLatin::compareUTF8 over a
// unit's table, which answers as the general compare does for text it
// holds and bails out otherwise. Each level reads both texts again, as the
// general compare does; the first reads every character, so a bail-out
// comes before any answer. A character's primary comes from its table word
// (ICU4C keeps an array of them in its settings).
//
// Follows ICU4C's collationfastlatin.cpp: the steps of the compare and its
// options. Changed: written again in C; ours are one reader for each side,
// the bounds for reordered digits.

#ifndef MLOC_SRC_COLLATION_FAST_COMPARE_H
#define MLOC_SRC_COLLATION_FAST_COMPARE_H

#include "collation_compare.h"
#include "collation_fast_latin.h"
#include "collation_tables.h"

#include <stddef.h>
#include <stdint.h>

enum
{
    // The compare's answer when the general one must decide.
    fastLatinBail = -2,
    // The last UTF-8 lead byte of the table's characters to U+017F.
    fastLatinMaxUtf8Lead = 0xC5,
};

// The settings as the fast compare reads them (ICU4C's getOptions).
typedef struct FastLatinOptions
{
    // The table's character words, after its head.
    const uint8_t* words;
    // The highest variable mini CE: below the long primaries when not
    // shifted.
    uint32_t variableTop;
    uint32_t strength;
    bool backwards;
    bool caseLevel;
    // Upper case first on the case level; case bits in the tertiaries,
    // upper case first there.
    bool upperFirst;
    bool tertiaryCase;
    bool tertiaryUpperFirst;
    // Digits bail out: numeric ordering, or digits reordered apart from
    // the groups before Latin.
    bool digitsBail;
    // With digits reordered, every character whose primary is a digit's
    // bails out too (superscript digits share the digits' primaries):
    // the mini primaries from 0's to 9's; empty otherwise. ICU4C bails
    // out on the ASCII digits alone and so orders U+00B3 before Z under
    // a reordering that puts digits after Latin, which its sort keys
    // do not.
    uint32_t digitLow;
    uint32_t digitHigh;
} FastLatinOptions;

// The options for a table (its words and count) under settings; false
// when the fast compare cannot serve them: no table, the identical
// strength, a variable top that ends no group, or a reordering that
// moves the groups before Latin.
MLOC_NODISCARD bool mlocFastLatinOptions(const CollationRoot* root,
                                         const CollationSettings* settings, const uint8_t* table,
                                         uint32_t count, FastLatinOptions* out);

// Whether the fast compare is worth trying on a text, as ICU4C's
// compareUTF8 decides: it is empty or starts with a byte up to the
// table's last two-byte lead (U+017F). One that starts otherwise is read
// by the general compare alone; the fast one would mostly bail out on
// it, and where it would not (General Punctuation, U+FFFE and U+FFFF)
// both answer alike.
MLOC_NODISCARD static inline bool mlocFastLatinMayHold(const uint8_t* text, size_t length)
{
    return length == 0 || text[0] <= fastLatinMaxUtf8Lead;
}

// mlocFastLatinMayHold for UTF-16, as ICU4C's compareUTF16 decides: up
// to U+017F.
MLOC_NODISCARD static inline bool mlocFastLatinMayHoldUtf16(const uint16_t* text, size_t length)
{
    return length == 0 || text[0] <= fastLatinMax;
}

// -1, 0 or 1 as a sorts before, with or after b up to the quaternary
// level, or fastLatinBail.
int mlocFastLatinCompare(const FastLatinOptions* options, const uint8_t* a, size_t aLength,
                         const uint8_t* b, size_t bLength);

// mlocFastLatinCompare over UTF-16 (ICU4C's compareUTF16), a lone
// surrogate bailing out.
int mlocFastLatinCompareUtf16(const FastLatinOptions* options, const uint16_t* a, size_t aLength,
                              const uint16_t* b, size_t bLength);

#endif

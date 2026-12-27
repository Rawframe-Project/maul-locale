// SPDX-License-Identifier: MIT AND Unicode-3.0
// Copyright (c) 2026 Sirac Ozmen
// © 2018 and later: Unicode, Inc. and others
//
// The ignorables at the ends of a unit or compact field (number_trim.h).
//
// Follows ICU4C's static_unicode_sets.cpp: the set of ignorables. Changed:
// written again in C; ours are the trimming.

#include "number_trim.h"

#include "invariant.h"

#include "maul-locale/base.h"

#include <stdbool.h>

// Whether a code point is one ICU trims from the ends of a unit or
// compact field: [[:Zs:][\u0009][:Bidi_Control:][:Variation_Selector:]]
// (its default ignorables).
MLOC_NODISCARD static bool Ignorable(uint32_t c)
{
    return c == 0x09 || c == 0x20 || c == 0xA0 || c == 0x061C || c == 0x1680 ||
           (c >= 0x180B && c <= 0x180F && c != 0x180E) || (c >= 0x2000 && c <= 0x200A) ||
           c == 0x200E || c == 0x200F || (c >= 0x202A && c <= 0x202F) || c == 0x205F ||
           (c >= 0x2066 && c <= 0x2069) || c == 0x3000 || (c >= 0xFE00 && c <= 0xFE0F) ||
           (c >= 0xE0100 && c <= 0xE01EF);
}

// The code point of the well-formed UTF-8 character at text, given its
// length (1 to 4).
static uint32_t Decode(const uint8_t* text, size_t length)
{
    MLOC_ASSERT(length >= 1 && length <= 4);
    static const uint8_t s_leadMasks[5] = {0, 0x7F, 0x1F, 0x0F, 0x07};
    uint32_t c = text[0] & s_leadMasks[length];
    for (size_t i = 1; i < length; i++)
    {
        c = c << 6 | (text[i] & 0x3F);
    }
    return c;
}

// The length of the character at text, from its lead byte.
static size_t CharAt(const uint8_t* text, size_t length)
{
    size_t n = text[0] < 0x80 ? 1 : text[0] < 0xE0 ? 2 : text[0] < 0xF0 ? 3 : 4;
    return n <= length ? n : 0;
}

// The length of the ignorable at text, or 0.
static size_t IgnorableAt(const uint8_t* text, size_t length)
{
    size_t n = length == 0 ? 0 : CharAt(text, length);
    return n != 0 && Ignorable(Decode(text, n)) ? n : 0;
}

// The length of the ignorable ending text, or 0.
static size_t IgnorableBefore(const uint8_t* text, size_t length)
{
    size_t n = 1;
    while (n < 4 && n < length && (text[length - n] & 0xC0) == 0x80)
    {
        n++;
    }
    return n <= length && IgnorableAt(text + length - n, n) == n ? n : 0;
}

void mlocIgnorableEnds(const uint8_t* text, size_t length, size_t* leadOut, size_t* trailOut)
{
    size_t lead = 0;
    for (size_t n = IgnorableAt(text, length); n != 0; n = IgnorableAt(text + lead, length - lead))
    {
        lead += n;
    }
    size_t trail = 0;
    for (size_t n = IgnorableBefore(text + lead, length - lead); n != 0;
         n = IgnorableBefore(text + lead, length - lead - trail))
    {
        trail += n;
    }
    *leadOut = lead;
    *trailOut = trail;
}

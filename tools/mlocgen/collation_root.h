// SPDX-License-Identifier: MIT AND Unicode-3.0 AND ICU
// Copyright (c) 2026 Sirac Ozmen
// © 2016 and later: Unicode, Inc. and others
// Copyright (c) 2000-2016, International Business Machines Corporation and others
// Copyright (c) 2012-2015, International Business Machines Corporation and others
//
// CLDR's root collation, FractionalUCA.txt, read into 64-bit collation
// elements as ICU's runtime root holds them: a primary in bits 63..32 with
// its bytes left-aligned, a secondary in 31..16 and a tertiary with its
// case bits in 15..0. Han takes ICU's implicit primaries from the
// [Unified_Ideograph] ranges, a step of 2 apart, or, read as the unihan
// root, from the [radical] lines' ranges in their radical-stroke order;
// U+FFFD and U+FFFF are left to the fixed weights the runtime gives them;
// FDD1 lines are script starts and FDD0 lines special primaries, not
// mappings.
//
// Follows ICU4C's genuca.cpp and collationbasedatabuilder.cpp: how the
// weights are read and Han's primaries made. Changed: written again in C;
// ours are the reader of the file and the table.

#ifndef MLOCGEN_COLLATION_ROOT_H
#define MLOCGEN_COLLATION_ROOT_H

#include <stddef.h>
#include <stdint.h>

enum
{
    rootMaxText = 8,
    rootMaxElements = 32,
    rootMaxHanRanges = 32,
    // ICU's trailing lead byte; the unassigned one is collation_tables.h's.
    rootTrailingByte = 0xFF,
    // The distance between the implicit primaries of two Han characters.
    rootHanStep = 2,
};

// One line's mapping: a string, with or without a prefix before it, to
// its elements.
typedef struct RootMapping
{
    uint32_t text[rootMaxText];
    uint32_t textLength;
    uint32_t prefix[rootMaxText];
    uint32_t prefixLength;
    uint64_t elements[rootMaxElements];
    uint32_t elementCount;
    // Whether an element names a Han character's ([U+4E00, 10]), whose
    // primary the Han order gives.
    bool hanReference;
} RootMapping;

// An FDD1 or FDD0 line: the code point after it and its first element.
typedef struct RootMarker
{
    uint32_t codePoint;
    uint64_t element;
} RootMarker;

typedef struct RootTable
{
    RootMapping* mappings;
    size_t count;
    // FDD1 lines (a script's first primary) and FDD0 lines (the numeric
    // lead byte, the reserved ranges, the inverse table's extra
    // elements).
    RootMarker* scriptStarts;
    size_t scriptStartCount;
    RootMarker* specials;
    size_t specialCount;
    // [Unified_Ideograph] ranges, start and end, in the file's order.
    uint32_t hanRanges[2 * rootMaxHanRanges];
    size_t hanRangeCount;
    uint32_t firstHanPrimary;
    // The [radical N=...:...] ranges, sorted by start: start, end and the
    // ordinal of start in radical-stroke order, three words a range; the
    // code points they hold.
    uint32_t* radicals;
    size_t radicalCount;
    uint32_t radicalCodePoints;
    // Read as the unihan root: Han's primaries in radical-stroke order,
    // firstHanPrimary for the radicals' code points.
    bool radicalOrder;
    // [top_byte XX ... COMPRESS]: lead bytes whose primaries compress.
    uint8_t compressible[256];
    // [UCA version = a.b.c]
    uint32_t version[3];
    // [fixed last secondary common byte XX], [fixed first ignorable
    // secondary byte XX] and [fixed first ignorable tertiary byte XX]:
    // the bounds between the weights of primary, secondary and tertiary
    // elements.
    uint8_t lastCommonSecondaryByte;
    uint8_t firstIgnorableSecondaryByte;
    uint8_t firstIgnorableTertiaryByte;
} RootTable;

// Reads the file; 0 with a message (a line number and what is wrong)
// when it does not read.
int RootRead(const char* path, RootTable* out, char* error, size_t errorSize);

// RootRead as ICU4C's unihan root: Han's primaries, and the elements
// that name them, in radical-stroke order.
int RootReadUnihan(const char* path, RootTable* out, char* error, size_t errorSize);

void RootFree(RootTable* table);

// A Han code point's element (common secondary and tertiary), or 0 when
// the code point is in no [Unified_Ideograph] range (no [radical] range,
// for the unihan root).
uint64_t RootHanElement(const RootTable* table, uint32_t codePoint);

#endif

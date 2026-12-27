// SPDX-License-Identifier: MIT AND Unicode-3.0
// Copyright (c) 2026 Sirac Ozmen
// © 2018 and later: Unicode, Inc. and others
//
// The parse sets (src/parse_tables.h): root's parseLenients compiled from
// their UnicodeSet patterns, and ICU's fixed sets computed with Maul
// Unicode's properties.
//
// Follows ICU4C's static_unicode_sets.cpp: which sets parsing reads and
// what the fixed ones hold. Changed: written again in C; ours are reading
// root's from CLDR's XML, and the tables.

#ifndef MLOCGEN_PARSE_GEN_H
#define MLOCGEN_PARSE_GEN_H

#include "cldr.h"
#include "datafile.h"

// Adds the parse sets' unit to a file; dies on data it cannot read.
void GenerateParseSets(Cldr* cldr, DataFile* file);

#endif

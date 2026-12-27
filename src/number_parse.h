// SPDX-License-Identifier: MIT AND Unicode-3.0
// Copyright (c) 2026 Sirac Ozmen
// © 2018 and later: Unicode, Inc. and others
//
// Number parsing: a formatter's text read back as a person types it, as
// ICU4C's DecimalFormat::parse reads it, into an exact decimal and the
// offset where the number ended.
//
// Follows ICU4C's numparse_impl.cpp and numparse_affixes.cpp: the order of
// the matchers, the affixes and the greedy run. Changed: written again in
// C; ours are the list of a fixed size and the exact decimal.

#ifndef MLOC_NUMBER_PARSE_H
#define MLOC_NUMBER_PARSE_H

#include "data_view.h"
#include "number_format.h"

#include "maul-locale/number.h"

#include <stddef.h>

// Whether a parse sets unit is as parse_tables.h lays it out.
MLOC_NODISCARD bool mlocValidParseSets(const DataView* view, DataSpan payload);

typedef struct ParseCurrency ParseCurrency;

// Parses text with a formatter of standard, scientific or engineering
// notation, as mlocNumberFormatter_Parse does; with a currency formatter's currency
// (parse_currency.h), as mlocCurrencyFormatter_Parse does, the currency read, or
// the formatter's, into codeOut (null for a number formatter).
mlocResult mlocParseWith(const Formatter* formatter, const ParseCurrency* currency,
                         const char* text, size_t length, mlocParseMode mode,
                         mlocDecimal* decimalOut, char* codeOut, size_t* endOut);

#endif

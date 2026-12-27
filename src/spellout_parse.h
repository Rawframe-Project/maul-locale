// SPDX-License-Identifier: MIT AND Unicode-3.0 AND ICU
// Copyright (c) 2026 Sirac Ozmen
// © 2016 and later: Unicode, Inc. and others
// Copyright (c) 1997-2015, International Business Machines Corporation and others
//
// Spell-out parsing: text read back by a formatter's group of rules as
// ICU4C 79's strict RuleBasedNumberFormat::parse reads it, the value
// exact.
//
// Follows ICU4C's nfrs.cpp, nfrule.cpp and nfsubs.cpp: the steps of the
// search and the bounds of each substitution. Changed: written again in C;
// ours are the compiled rules, exact decimals, and the memory and limit of
// the search.

#ifndef MLOC_SPELLOUT_PARSE_H
#define MLOC_SPELLOUT_PARSE_H

#include "spellout_format.h"

#include <stddef.h>
#include <stdint.h>

// Reads text by every public, parseable rule set of a formatter's group,
// keeping the longest match (the first of equal ones). Returns
// mloc_success with the value and the bytes read; mloc_errorSyntax, the
// end 0, when no rule set reads anything or the group cannot be parsed;
// mloc_errorLimit when a value passes a decimal's digits or the search
// its steps; mloc_errorFormat for rules chained past the frames. The
// workspace holds the searches remembered.
mlocResult mlocReadSpellout(const SpelloutFormat* format, const uint8_t* text, size_t length,
                            mlocSpelloutWorkspace* workspace, mlocDecimal* valueOut,
                            size_t* endOut);

#endif

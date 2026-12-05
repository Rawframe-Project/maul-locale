// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Sirac Ozmen
//
// The validators of the plural units, for the kind list, and the rule sets
// by index, for the number part.

#ifndef MLOC_PLURAL_H
#define MLOC_PLURAL_H

#include "data_view.h"

#include "maul-locale/plural.h"

MLOC_NODISCARD bool mlocValidPlurals(const DataView* view, DataSpan payload);
MLOC_NODISCARD bool mlocValidPluralRanges(const DataView* view, DataSpan payload);

// mlocInitPluralRules for a data set and a locale the caller has checked
// (mlocValidDataSet, mlocLocaleValid), as a formatter does when it is
// made, and a type it names.
mlocResult mlocMakePluralRules(const mlocDataSet* data, const mlocLocale* locale,
                               mlocPluralType type, mlocPluralRules* rulesOut);

// The index of a locale's rule set of a type, as mlocInitPluralRules
// finds it, for a part that keeps only the index.
mlocResult mlocFindPluralRule(const mlocDataSet* data, const mlocLocale* locale,
                              mlocPluralType type, uint8_t* ruleOut);

// The index of the rule set of rules mlocInitPluralRules made, as
// mlocFindPluralRule gives it.
uint8_t mlocPluralRuleOf(const mlocPluralRules* rules);

// The category a rule set gives operands; the index from
// mlocFindPluralRule.
mlocPluralCategory mlocSelectPluralRule(uint8_t rule, const mlocPluralOperands* operands);

// A range's category by valid cardinal rules' table, other where it has no
// entry, as ICU's StandardPluralRanges resolves the plural of a unit or
// currency name around a range.
mlocPluralCategory mlocResolvePluralRange(const mlocPluralRules* rules, mlocPluralCategory start,
                                          mlocPluralCategory end);

#endif

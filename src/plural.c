// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Sirac Ozmen
//
// Plural rules: a locale's unit names its compiled rule sets and range
// table; the rules value keeps the rule's index and a copy of the table,
// so selecting reads no data. The units' layout is in plural_rules.h.

#include "plural.h"

#include "bytes.h"
#include "data_format.h"
#include "data_view.h"
#include "decimal.h"
#include "invariant.h"
#include "kinds.h"
#include "locale_fallback.h"
#include "locale_valid.h"
#include "plural_rules.h"

#include "maul-locale/plural.h"

#include <stddef.h>
#include <string.h>

enum
{
    categoryCount = 6,
    // Marks a value the library made.
    rulesStamp = 0xA5,
};

// The opaque value's bytes.
typedef struct Rules
{
    uint8_t rule;
    uint8_t type;
    uint8_t hasRanges;
    uint8_t stamp;
    uint8_t ranges[pluralRangeSize];
} Rules;

static_assert(sizeof(Rules) == sizeof(mlocPluralRules), "the rules fill their opaque value");

MLOC_NODISCARD static bool ValidRule(uint8_t rule, uint8_t ordinal)
{
    return rule == pluralNone ||
           (rule < mlocPluralRuleSetCount && mlocPluralRuleSets[rule].ordinal == ordinal);
}

MLOC_NODISCARD static bool ValidTable(const uint8_t* table)
{
    for (int k = 0; k < pluralRangeSize; k++)
    {
        if (table[k] >= categoryCount && table[k] != pluralNone)
        {
            return false;
        }
    }
    return true;
}

bool mlocValidPluralRanges(const DataView* view, DataSpan payload)
{
    (void)view;
    if (payload.size < pluralRangesHeaderSize ||
        payload.size != pluralRangesHeaderSize + (size_t)payload.bytes[0] * pluralRangeSize ||
        mlocLoad32(payload.bytes) >> 8 != 0 || mlocLoad32(payload.bytes + 4) != 0)
    {
        return false;
    }
    for (uint32_t t = 0; t < payload.bytes[0]; t++)
    {
        if (!ValidTable(payload.bytes + pluralRangesHeaderSize + (size_t)t * pluralRangeSize))
        {
            return false;
        }
    }
    return true;
}

bool mlocValidPlurals(const DataView* view, DataSpan payload)
{
    // The range table is not looked up here: validators run unit by unit,
    // and the ranges unit, which sorts after this kind, has not had its
    // bounds checked yet. mlocInitPluralRules takes an index past the
    // tables as no table.
    (void)view;
    return payload.size == pluralUnitSize && payload.bytes[3] == 0 &&
           mlocLoad32(payload.bytes + 4) == 0 && ValidRule(payload.bytes[0], 0) &&
           ValidRule(payload.bytes[1], 1);
}

mlocResult mlocInitPluralRules(const mlocDataSet* data, const mlocLocale* locale,
                               mlocPluralType type, mlocPluralRules* rulesOut)
{
    if (rulesOut == nullptr || !mlocValidDataSet(data) || !mlocLocaleValid(locale) ||
        (type != mloc_pluralCardinal && type != mloc_pluralOrdinal))
    {
        return mloc_errorInvalid;
    }
    return mlocMakePluralRules(data, locale, type, rulesOut);
}

mlocResult mlocMakePluralRules(const mlocDataSet* data, const mlocLocale* locale,
                               mlocPluralType type, mlocPluralRules* rulesOut)
{
    MLOC_ASSERT(type == mloc_pluralCardinal || type == mloc_pluralOrdinal);
    DataSpan unit;
    bool fellBack = false;
    DataView view;
    if (!mlocFindLocaleUnit(data, mloc_componentPlurals, kindPlurals, locale, &unit, &fellBack,
                            &view))
    {
        return mloc_errorNotFound;
    }
    Rules rules = {.rule = unit.bytes[type], .type = (uint8_t)type, .stamp = rulesStamp};
    if (rules.rule == pluralNone)
    {
        return mloc_errorNotFound;
    }
    // mlocValidPlurals checked that each index names a rule set of its
    // type.
    MLOC_ASSERT(rules.rule < mlocPluralRuleSetCount &&
                mlocPluralRuleSets[rules.rule].ordinal == type);
    memset(rules.ranges, pluralNone, sizeof(rules.ranges));
    DataSpan ranges;
    // The range table of the source that holds the unit, which its index
    // names.
    if (unit.bytes[2] != pluralNone &&
        mlocFindDataUnit(&view, kindPluralRanges, dataNoLocale, &ranges) &&
        unit.bytes[2] < ranges.bytes[0])
    {
        memcpy(rules.ranges,
               ranges.bytes + pluralRangesHeaderSize + (size_t)unit.bytes[2] * pluralRangeSize,
               pluralRangeSize);
        rules.hasRanges = 1;
    }
    memcpy(rulesOut, &rules, sizeof(rules));
    return fellBack ? mloc_fellBack : mloc_success;
}

uint8_t mlocPluralRuleOf(const mlocPluralRules* rules)
{
    Rules r;
    memcpy(&r, rules, sizeof(r));
    return r.rule;
}

mlocResult mlocFindPluralRule(const mlocDataSet* data, const mlocLocale* locale,
                              mlocPluralType type, uint8_t* ruleOut)
{
    mlocPluralRules opaque;
    mlocResult result = mlocInitPluralRules(data, locale, type, &opaque);
    if (result >= 0)
    {
        *ruleOut = mlocPluralRuleOf(&opaque);
    }
    return result;
}

// A rule set's category of the operands. Every caller's rule was checked
// (mlocValidPlurals, or the formatter's or rules' read), and a generated
// rule set gives one of the six categories.
static mlocPluralCategory Select(uint32_t rule, const mlocPluralOperands* operands)
{
    MLOC_ASSERT(rule < mlocPluralRuleSetCount);
    uint8_t category = mlocPluralRuleSets[rule].select(operands);
    MLOC_ASSERT(category < categoryCount);
    return (mlocPluralCategory)category;
}

mlocPluralCategory mlocSelectPluralRule(uint8_t rule, const mlocPluralOperands* operands)
{
    return Select(rule, operands);
}

// The rules of an opaque value, or false when the library did not make
// it. Only the header is read here: the range table is checked byte by
// byte where it is read.
MLOC_NODISCARD static bool Read(const mlocPluralRules* opaque, Rules* rules)
{
    if (opaque == nullptr)
    {
        return false;
    }
    memcpy(rules, opaque, offsetof(Rules, ranges));
    return rules->stamp == rulesStamp && rules->type <= mloc_pluralOrdinal &&
           rules->hasRanges <= 1 && rules->rule < mlocPluralRuleSetCount &&
           mlocPluralRuleSets[rules->rule].ordinal == rules->type;
}

mlocResult mlocPluralRules_SelectOperands(const mlocPluralRules* rules,
                                          const mlocPluralOperands* operands,
                                          mlocPluralCategory* categoryOut)
{
    Rules r;
    if (!Read(rules, &r) || operands == nullptr || categoryOut == nullptr)
    {
        return mloc_errorInvalid;
    }
    *categoryOut = Select(r.rule, operands);
    return mloc_success;
}

mlocResult mlocPluralRules_Select(const mlocPluralRules* rules, const mlocDecimal* decimal,
                                  mlocPluralCategory* categoryOut)
{
    Rules r;
    if (!Read(rules, &r) || decimal == nullptr || categoryOut == nullptr)
    {
        return mloc_errorInvalid;
    }
    if (!mlocValidDecimal(decimal))
    {
        return mloc_errorInvalid;
    }
    if (decimal->kind != mloc_decimalFinite)
    {
        *categoryOut = mloc_pluralOther;
        return mloc_success;
    }
    mlocPluralOperands operands;
    mlocFillPluralOperands(decimal, &operands);
    *categoryOut = Select(r.rule, &operands);
    return mloc_success;
}

mlocResult mlocPluralRules_SelectInteger(const mlocPluralRules* rules, int64_t value,
                                         mlocPluralCategory* categoryOut)
{
    Rules r;
    if (!Read(rules, &r) || categoryOut == nullptr)
    {
        return mloc_errorInvalid;
    }
    // The magnitude in unsigned arithmetic, which INT64_MIN needs; past 18
    // digits, 10^18 plus its low 18 digits, as for a decimal.
    const uint64_t wide = 1000000000000000000u;
    uint64_t magnitude = value < 0 ? 0u - (uint64_t)value : (uint64_t)value;
    mlocPluralOperands operands = {.i = magnitude < wide ? magnitude : wide + magnitude % wide};
    *categoryOut = Select(r.rule, &operands);
    return mloc_success;
}

mlocResult mlocPluralRules_SelectRange(const mlocPluralRules* rules, mlocPluralCategory start,
                                       mlocPluralCategory end, mlocPluralCategory* categoryOut)
{
    Rules r;
    if (!Read(rules, &r) || r.type != mloc_pluralCardinal || categoryOut == nullptr ||
        (uint32_t)start >= categoryCount || (uint32_t)end >= categoryCount)
    {
        return mloc_errorInvalid;
    }
    const uint8_t* table = (const uint8_t*)rules->opaque + offsetof(Rules, ranges);
    uint8_t category = table[start * categoryCount + end];
    if (category >= categoryCount && category != pluralNone)
    {
        return mloc_errorInvalid;
    }
    *categoryOut = category == pluralNone ? end : (mlocPluralCategory)category;
    return mloc_success;
}

mlocPluralCategory mlocResolvePluralRange(const mlocPluralRules* rules, mlocPluralCategory start,
                                          mlocPluralCategory end)
{
    // Both ends are categories a rule set gave.
    MLOC_ASSERT((uint32_t)start < categoryCount && (uint32_t)end < categoryCount);
    const uint8_t* table = (const uint8_t*)rules->opaque + offsetof(Rules, ranges);
    uint8_t category = table[start * categoryCount + end];
    return category < categoryCount ? (mlocPluralCategory)category : mloc_pluralOther;
}

mlocResult mlocPluralRules_GetCategories(const mlocPluralRules* rules, uint32_t* categoriesOut)
{
    Rules r;
    if (!Read(rules, &r) || categoriesOut == nullptr)
    {
        return mloc_errorInvalid;
    }
    *categoriesOut = mlocPluralRuleSets[r.rule].categories;
    return mloc_success;
}

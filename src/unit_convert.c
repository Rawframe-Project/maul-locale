// SPDX-License-Identifier: MIT AND Unicode-3.0
// Copyright (c) 2026 Sirac Ozmen
// © 2020 and later: Unicode, Inc. and others
//
// Exact unit conversion (unit_convert.h). A value in flight is
// ±a / b * 10^e with a and b fixed-width integers and e kept apart, so a
// decimal of any exponent scales without the integers growing; an
// offset needs the power folded in first, and fails only when the
// integers cannot hold it.
//
// Follows ICU4C's units_converter.cpp: the steps between a Beaufort force
// and a speed. Changed: written again in C; ours are the exact arithmetic,
// and all other conversions.

#include "unit_convert.h"

#include "bytes.h"
#include "decimal.h"
#include "invariant.h"
#include "number_precision.h"
#include "unit_tables.h"

#include "maul-locale/unit.h"

#include <assert.h>
#include <string.h>

static_assert(wideLimbs * 32 == MLOC_MAX_UNIT_SCALE_BITS,
              "the exact integers are as wide as the public bound says");

enum
{
    // The significant digits an inexact conversion keeps by default: two
    // fewer than it computes, so that rounding to odd makes them exact.
    defaultDigits = 38,
    // The digits a conversion computes before rounding to odd.
    convertDigits = MLOC_MAX_DECIMAL_DIGITS,
    // Past this power of ten a value is beyond every Beaufort force or
    // below the first.
    beaufortReach = 64,
};

MLOC_NODISCARD static bool MultiplyPower(Wide* w, uint32_t base, uint32_t times)
{
    for (uint32_t i = 0; i < times; i++)
    {
        if (!mlocWideMultiplyAdd(w, base, 0))
        {
            return false;
        }
    }
    return true;
}

// Multiplies a size by a factor raised to a count: numerator by
// numerator, denominator by denominator.
MLOC_NODISCARD static bool MultiplyBy(Wide* numerator, Wide* denominator, const Wide* n,
                                      const Wide* d, uint32_t count)
{
    for (uint32_t i = 0; i < count; i++)
    {
        if (!mlocWideMultiply(numerator, numerator, n) ||
            !mlocWideMultiply(denominator, denominator, d))
        {
            return false;
        }
    }
    return true;
}

// Multiplies a size by a prefix's value raised to a count.
MLOC_NODISCARD static bool MultiplyPrefix(Wide* numerator, Wide* denominator, const uint8_t* prefix,
                                          uint32_t count)
{
    int8_t power10 = (int8_t)prefix[5];
    uint32_t times = count * (uint32_t)(power10 < 0 ? -power10 : power10);
    if (prefix[6] != 0)
    {
        return MultiplyPower(numerator, 1024, count * prefix[6]);
    }
    return power10 > 0 ? mlocWideScale10(numerator, times) : mlocWideScale10(denominator, times);
}

MLOC_NODISCARD static bool MultiplyConstant(Wide* w, uint64_t constant)
{
    Wide c = mlocWideOf(constant);
    return mlocWideMultiply(w, w, &c);
}

// Whether a part converts with its simple unit's offset or table: alone,
// of power 1, without a prefix or constants.
MLOC_NODISCARD static bool Alone(const UnitId* id)
{
    return id->count == 1 && id->parts[0].power == 1 && id->parts[0].prefix < 0 &&
           id->numeratorConstant == 1 && id->denominatorConstant == 1;
}

// Adds a single unit to a scale: its dimensions, its size and its
// prefix's raised to its power, and when it stands alone its offset or
// table.
static mlocResult ScalePart(const UnitTable* t, const UnitPart* part, bool alone, UnitScale* s)
{
    const uint8_t* simple = part->currency ? nullptr : mlocSimpleUnit(t, part->simple);
    if (simple == nullptr || simple[simpleBase] == unitNoBase ||
        ((simple[simpleFlags] & unitBeaufort) != 0 && !alone))
    {
        return mloc_errorInvalid;
    }
    const uint8_t* base = mlocBaseUnit(t, simple[simpleBase]);
    for (uint32_t d = 0; d < unitMaxDimensions; d++)
    {
        int net = base[baseNumerator + d] - base[baseDenominator + d];
        s->dimensions[d] = (int16_t)(s->dimensions[d] + part->power * net);
    }
    UnitFactor f;
    mlocReadUnitFactor(t, part->simple, &f);
    bool denominator = part->power < 0;
    uint32_t count = (uint32_t)(denominator ? -part->power : part->power);
    Wide* top = denominator ? &s->denominator : &s->numerator;
    Wide* bottom = denominator ? &s->numerator : &s->denominator;
    if (!MultiplyBy(top, bottom, &f.numerator, &f.denominator, count) ||
        (part->prefix >= 0 &&
         !MultiplyPrefix(top, bottom, mlocUnitPrefix(t, (uint32_t)part->prefix), count)))
    {
        return mloc_errorLimit;
    }
    if (alone)
    {
        s->offset = (simple[simpleFlags] & unitOffset) != 0;
        s->beaufort = (simple[simpleFlags] & unitBeaufort) != 0;
        s->offsetNumerator = f.offsetNumerator;
        s->offsetDenominator = f.offsetDenominator;
    }
    return mloc_success;
}

mlocResult mlocScaleUnit(const UnitTable* t, const UnitId* id, UnitScale* out)
{
    if (id->mixed)
    {
        return mloc_errorInvalid;
    }
    UnitScale s = {.numerator = mlocWideOf(1), .denominator = mlocWideOf(1)};
    for (uint32_t i = 0; i < id->count; i++)
    {
        mlocResult r = ScalePart(t, &id->parts[i], Alone(id), &s);
        if (r != mloc_success)
        {
            return r;
        }
    }
    if (!MultiplyConstant(&s.numerator, id->numeratorConstant) ||
        !MultiplyConstant(&s.denominator, id->denominatorConstant))
    {
        return mloc_errorLimit;
    }
    *out = s;
    return mloc_success;
}

// The decimal's value: its digits as an integer, its last digit's power.
bool mlocUnitValueOf(const mlocDecimal* d, UnitValue* out)
{
    *out = (UnitValue){.b = mlocWideOf(1),
                       .e = d->exponent,
                       .negative = d->negative != 0,
                       .infinite = d->kind == mloc_decimalInfinity};
    for (uint32_t i = 0; i < d->count; i++)
    {
        if (!mlocWideMultiplyAdd(&out->a, 10, d->digits[i]))
        {
            return false;
        }
    }
    return true;
}

// Folds the power of ten into the integers.
MLOC_NODISCARD static bool Fold(UnitValue* x)
{
    if (x->e > MLOC_MAX_DECIMAL_EXPONENT || x->e < -MLOC_MAX_DECIMAL_EXPONENT)
    {
        return false;
    }
    bool ok =
        x->e > 0 ? mlocWideScale10(&x->a, (uint32_t)x->e) : mlocWideScale10(&x->b, (uint32_t)-x->e);
    x->e = 0;
    return ok;
}

// x = x + sign * n / d, the power folded in first.
MLOC_NODISCARD static bool AddFraction(UnitValue* x, const Wide* n, const Wide* d, bool negative)
{
    MLOC_ASSERT(!mlocWideIsZero(d) && !mlocWideIsZero(&x->b));
    if (x->infinite || mlocWideIsZero(n))
    {
        return true;
    }
    Wide left;
    Wide right;
    if (!Fold(x) || !mlocWideMultiply(&left, &x->a, d) || !mlocWideMultiply(&right, n, &x->b) ||
        !mlocWideMultiply(&x->b, &x->b, d))
    {
        return false;
    }
    if (x->negative == negative)
    {
        return mlocWideAdd(&x->a, &left, &right);
    }
    int c = mlocWideCompare(&right, &left);
    mlocWideSubtract(&x->a, c > 0 ? &right : &left, c > 0 ? &left : &right);
    // A sum of zero is positive: -273.15 degrees Celsius is 0 kelvin.
    x->negative = c > 0 ? negative : c < 0 && x->negative;
    return true;
}

// The Beaufort force's middle speed in its base unit: |x| rounded to a
// force, half up, within the table (as ICU's scaleToBase).
MLOC_NODISCARD static bool FromBeaufort(const UnitTable* t, UnitValue* x)
{
    uint32_t last = t->beaufortCount - 2;
    uint32_t force = last;
    if (!x->infinite)
    {
        // force = floor(|x| + 1/2) = floor((2a + b) / 2b) * 10^e folded.
        UnitValue y = *x;
        Wide twice;
        Wide sum;
        Wide divisor;
        // Far past the table either way, the force is its last or 0.
        if (y.e > beaufortReach || y.e < -beaufortReach)
        {
            y = (UnitValue){.a = mlocWideOf(y.e > 0 ? last : 0), .b = mlocWideOf(1)};
        }
        if (!Fold(&y) || !mlocWideAdd(&twice, &y.a, &y.a) || !mlocWideAdd(&sum, &twice, &y.b) ||
            !mlocWideAdd(&divisor, &y.b, &y.b))
        {
            return false;
        }
        Wide quotient;
        mlocWideDivide(&sum, &divisor, &quotient, nullptr);
        Wide cap = mlocWideOf(last);
        force = mlocWideCompare(&quotient, &cap) > 0 ? last
                                                     : (quotient.count == 0 ? 0 : quotient.limb[0]);
    }
    // The validator gave the table two entries or more, and the force is
    // capped at the one before the last.
    MLOC_ASSERT(t->beaufortCount >= 2 && force + 1 < t->beaufortCount);
    uint32_t low = mlocLoad16(t->beaufort + 2 * force);
    uint32_t high = mlocLoad16(t->beaufort + 2 * (force + 1));
    *x = (UnitValue){.a = mlocWideOf(low + high), .b = mlocWideOf(20)};
    return true;
}

// The Beaufort force whose range holds |x| (as ICU's baseToScale).
MLOC_NODISCARD static bool ToBeaufort(const UnitTable* t, UnitValue* x)
{
    uint32_t last = t->beaufortCount - 2;
    uint32_t force = 0;
    bool huge = x->infinite || x->e > beaufortReach;
    bool tiny = !huge && (mlocWideIsZero(&x->a) || x->e < -beaufortReach);
    if (huge)
    {
        force = last;
    }
    else if (!tiny)
    {
        UnitValue y = *x;
        if (!Fold(&y) || !mlocWideMultiplyAdd(&y.a, 10, 0))
        {
            return false;
        }
        // The tenths of a meter per second: force i while 10|x| >= its least.
        for (uint32_t i = 1; i <= last; i++)
        {
            Wide least = mlocWideOf(mlocLoad16(t->beaufort + 2 * i));
            Wide scaled;
            if (!mlocWideMultiply(&scaled, &least, &y.b))
            {
                return false;
            }
            force = mlocWideCompare(&y.a, &scaled) >= 0 ? i : force;
        }
    }
    *x = (UnitValue){.a = mlocWideOf(force), .b = mlocWideOf(1)};
    return true;
}

// Writes x as 40 digits rounded to odd.
mlocResult mlocUnitValueDecimal(const UnitValue* x, mlocDecimal* out, bool* exactOut)
{
    mlocDecimal d = {.negative = x->negative};
    *exactOut = true;
    if (x->infinite)
    {
        d.kind = mloc_decimalInfinity;
        *out = d;
        return mloc_success;
    }
    if (mlocWideIsZero(&x->a))
    {
        *out = d;
        return mloc_success;
    }
    MLOC_ASSERT(!mlocWideIsZero(&x->b));
    // a * 10^k / b has 41 or 42 digits.
    int64_t k = (int64_t)convertDigits + 1 -
                ((int64_t)mlocWideDigitCount(&x->a) - mlocWideDigitCount(&x->b));
    Wide a = x->a;
    Wide b = x->b;
    if (!(k >= 0 ? mlocWideScale10(&a, (uint32_t)k) : mlocWideScale10(&b, (uint32_t)-k)))
    {
        return mloc_errorLimit;
    }
    Wide q;
    Wide r;
    mlocWideDivide(&a, &b, &q, &r);
    bool sticky = !mlocWideIsZero(&r);
    int64_t exponent = x->e - k;
    for (uint32_t n = mlocWideDigitCount(&q); n > convertDigits; n--, exponent++)
    {
        sticky |= mlocWideDivideSmall(&q, 10) != 0;
    }
    // Exactly 40 digits are left, the first not zero, so trimming the
    // last zeros below stops.
    MLOC_ASSERT(mlocWideDigitCount(&q) == convertDigits);
    uint8_t digits[convertDigits];
    for (uint32_t i = convertDigits; i-- > 0;)
    {
        digits[i] = (uint8_t)mlocWideDivideSmall(&q, 10);
    }
    if (sticky && (digits[convertDigits - 1] == 0 || digits[convertDigits - 1] == 5))
    {
        digits[convertDigits - 1]++;
    }
    uint32_t count = convertDigits;
    while (digits[count - 1] == 0)
    {
        count--;
        exponent++;
    }
    if (exponent < -MLOC_MAX_DECIMAL_EXPONENT || exponent + count - 1 > MLOC_MAX_DECIMAL_EXPONENT)
    {
        return mloc_errorLimit;
    }
    memcpy(d.digits, digits, count);
    d.count = (uint8_t)count;
    d.exponent = (int32_t)exponent;
    d.fractionDigits = exponent < 0 ? (int32_t)-exponent : 0;
    *exactOut = !sticky;
    *out = d;
    return mloc_success;
}

MLOC_NODISCARD static bool Opposite(const UnitScale* a, const UnitScale* b)
{
    for (uint32_t d = 0; d < unitMaxDimensions; d++)
    {
        if (a->dimensions[d] != -b->dimensions[d])
        {
            return false;
        }
    }
    return true;
}

// x = x * n / d.
MLOC_NODISCARD static bool Scale(UnitValue* x, const Wide* n, const Wide* d)
{
    MLOC_ASSERT(!mlocWideIsZero(n) && !mlocWideIsZero(d));
    return mlocWideMultiply(&x->a, &x->a, n) && mlocWideMultiply(&x->b, &x->b, d);
}

// x = 1 / x: zero gives an infinity and an infinity zero.
void mlocInvertUnitValue(UnitValue* x)
{
    if (x->infinite || mlocWideIsZero(&x->a))
    {
        bool infinite = !x->infinite;
        *x = (UnitValue){.b = mlocWideOf(1), .negative = x->negative, .infinite = infinite};
        return;
    }
    Wide a = x->a;
    x->a = x->b;
    x->b = a;
    x->e = -x->e;
}

bool mlocUnitValueToBase(const UnitTable* t, const UnitScale* scale, UnitValue* x)
{
    return scale->beaufort ? FromBeaufort(t, x)
                           : Scale(x, &scale->numerator, &scale->denominator) &&
                                 (!scale->offset || AddFraction(x, &scale->offsetNumerator,
                                                                &scale->offsetDenominator, false));
}

bool mlocUnitValueFromBase(const UnitTable* t, const UnitScale* scale, UnitValue* x)
{
    if (scale->beaufort)
    {
        return ToBeaufort(t, x);
    }
    return (!scale->offset ||
            AddFraction(x, &scale->offsetNumerator, &scale->offsetDenominator, true)) &&
           Scale(x, &scale->denominator, &scale->numerator);
}

bool mlocUnitValueAtLeast(const UnitValue* x, const Wide* n, const Wide* d)
{
    if (x->infinite || mlocWideIsZero(n))
    {
        return true;
    }
    if (mlocWideIsZero(&x->a))
    {
        return false;
    }
    // |x| >= n / d as a * d >= n * b, the power folded in; past the
    // integers the power decides alone.
    UnitValue y = *x;
    Wide left;
    Wide right;
    if (!Fold(&y) || !mlocWideMultiply(&left, &y.a, d) || !mlocWideMultiply(&right, n, &y.b))
    {
        return x->e > 0;
    }
    return mlocWideCompare(&left, &right) >= 0;
}

bool mlocSplitUnitValue(UnitValue* x, Wide* integerOut)
{
    MLOC_ASSERT(!x->infinite && !mlocWideIsZero(&x->b));
    if (!Fold(x))
    {
        return false;
    }
    Wide remainder;
    mlocWideDivide(&x->a, &x->b, integerOut, &remainder);
    x->a = remainder;
    x->negative = false;
    return true;
}

UnitValue mlocUnitValueOfInteger(const Wide* integer)
{
    return (UnitValue){.a = *integer, .b = mlocWideOf(1)};
}

mlocResult mlocConvertScaled(const UnitTable* t, const UnitScale* from, const UnitScale* to,
                             const mlocDecimal* value, mlocDecimal* out, bool* exactOut)
{
    bool same = memcmp(from->dimensions, to->dimensions, sizeof(from->dimensions)) == 0;
    bool reciprocal = !same && Opposite(from, to);
    if ((!same && !reciprocal) || (reciprocal && (from->beaufort || to->beaufort)))
    {
        return mloc_errorInvalid;
    }
    if (value->kind == mloc_decimalNaN)
    {
        *out = *value;
        *exactOut = true;
        return mloc_success;
    }
    UnitValue x;
    if (!mlocUnitValueOf(value, &x))
    {
        return mloc_errorLimit;
    }
    bool ok = mlocUnitValueToBase(t, from, &x);
    if (ok && reciprocal)
    {
        mlocInvertUnitValue(&x);
    }
    ok = ok && mlocUnitValueFromBase(t, to, &x);
    return ok ? mlocUnitValueDecimal(&x, out, exactOut) : mloc_errorLimit;
}

mlocResult mlocRoundConverted(mlocDecimal* d, bool exact, const mlocPrecision* precision)
{
    if (d->kind != mloc_decimalFinite)
    {
        return mloc_success;
    }
    if (precision != nullptr && precision->kind != mloc_precisionNone)
    {
        return mlocApplyPrecision(precision, d);
    }
    if (exact)
    {
        return mloc_success;
    }
    int64_t position = mlocTopPower(d) - defaultDigits + 1;
    mlocResult r = mlocRoundDecimal(
        d, (int32_t)(position < -MLOC_MAX_DECIMAL_EXPONENT ? -MLOC_MAX_DECIMAL_EXPONENT : position),
        1, mloc_roundHalfEven);
    // Shown as the digits it holds, without the zeros rounding left.
    d->fractionDigits = d->exponent < 0 ? -d->exponent : 0;
    return r;
}

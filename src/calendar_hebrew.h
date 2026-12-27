// SPDX-License-Identifier: MIT AND Apache-2.0
// Copyright (c) 2026 Sirac Ozmen
// By Edward M. Reingold and Nachum Dershowitz, who retain all rights to
// their functions except as granted in the License (CALENDRICA 4.0)
//
// The Hebrew calendar: the molad and the postponements of Calendrical
// Calculations, months in civil order from Tishrei, Adar I the leap month
// (code 'M05L'). Days are those of maul-locale/calendar.h; years are Anno
// Mundi.
//
// Follows the Lisp functions of Calendrical Calculations (calendar.l;
// Apache License 2.0, LICENSES/Apache-2.0-calendrical-calculations.txt):
// the elapsed days, the new year and the estimate of a year. Changed:
// written again in C; ours are the months.

#ifndef MLOC_CALENDAR_HEBREW_H
#define MLOC_CALENDAR_HEBREW_H

#include "calendar_arith.h"

#include <stdint.h>

CalendarDate mlocHebrewFromDay(int32_t day);

// The day of a valid year, month (its place in the year) and day.
int64_t mlocHebrewToDay(int64_t year, uint32_t month, uint32_t day);

MLOC_NODISCARD bool mlocHebrewLeap(int64_t year);
uint32_t mlocHebrewMonths(int64_t year);
uint32_t mlocHebrewDaysInMonth(int64_t year, uint32_t month);

#endif

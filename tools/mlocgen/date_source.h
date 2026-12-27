// SPDX-License-Identifier: MIT AND Unicode-3.0 AND ICU
// Copyright (c) 2026 Sirac Ozmen
// © 2016 and later: Unicode, Inc. and others
// Copyright (c) 2007-2016, International Business Machines Corporation and others
// Copyright (c) 2008-2016, International Business Machines Corporation and others
//
// A locale's date patterns read from CLDR into a pattern generator
// (skeleton.h) as ICU's DateTimePatternGenerator reads them: the
// standard time and date formats, then availableFormats from the locale
// up its parents and through root's calendar aliases, the atTime glue,
// appendItems, the field names, the decimal separator and the hour
// letters of the locale's region (supplementalData's timeData).
//
// Follows ICU4C's dtptngen.cpp and dtitvinf.cpp: the order in which
// patterns are read, and the names of the requests. Changed: written again
// in C; ours are reading them from CLDR's XML.

#ifndef MLOCGEN_DATE_SOURCE_H
#define MLOCGEN_DATE_SOURCE_H

#include "cldr.h"
#include "map.h"
#include "skeleton.h"

#include <stddef.h>

// timeData, likelySubtags, calendarData's eras and the day period
// rules, read once.
typedef struct DateSupplement
{
    // A region or locale to its hours: "preferred allowed allowed...".
    Map hours;
    // A language, language_Script or und_Script to its likely tag.
    Map likely;
    // "calendar code" ("japanese reiwa") to the era's CLDR type ("236").
    Map eras;
    // A locale id to its day period rules (day_periods_gen.h).
    Map dayPeriods;
} DateSupplement;

int DateSupplementLoad(DateSupplement* s, const char* commonDirectory, char* errorOut,
                       size_t errorCapacity);
void DateSupplementFree(DateSupplement* s);

// Fills an initialized generator for a CLDR locale id ("en_US",
// "zh_Hant") and calendar type ("gregorian").
void DateSourceLoad(Cldr* cldr, const DateSupplement* s, const char* locale, const char* calendar,
                    PatternGenerator* g);

// Fills an initialized generator as DateSourceLoad does but without the
// standard time and date formats, as ICU's createInstanceNoStdPat, which
// ICU's standard time formats match their skeletons in when the locale
// asks for another hour cycle or region.
void DateSourceLoadItems(Cldr* cldr, const DateSupplement* s, const char* locale,
                         const char* calendar, PatternGenerator* g);

// Prints the pattern of each line of standard input, "locale<TAB>calendar
// <TAB>skeleton", for tools/check_skeletons.py.
// A locale's intervalFormats in a calendar, along its chain and root's
// aliases as ICU's DateIntervalInfo loads them.
typedef struct IntervalItems IntervalItems;
void DateSourceLoadIntervals(Cldr* cldr, const char* locale, const char* calendar,
                             IntervalItems* items);

// Answers lines "locale\tcalendar\tskeleton" with the skeleton's interval
// patterns per greatest difference, as mlocgen intervals.
int PrintIntervals(const char* commonDirectory, char* errorOut, size_t errorCapacity);

int PrintSkeletons(const char* commonDirectory, char* errorOut, size_t errorCapacity);

// The datetimeSkeleton of a date length (0 long, 1 medium, 2 short).
const char* DateSkeletonOf(Cldr* cldr, const char* locale, const char* calendar, int length);

// The value of a path under a calendar ("months/monthContext[...]/..."),
// resolved by CLDR's inheritance, or null.
const char* DateCalendarValue(Cldr* cldr, const char* locale, const char* calendar,
                              const char* rest);

// A standard date format's pattern (0 full, 1 long, 2 medium, 3 short),
// or null.
const char* DateStandardPattern(Cldr* cldr, const char* locale, const char* calendar, int length);

// The numbering override of a standard date format ("hanidec",
// "y=jpanyear"), or null: the first one along the chain and root's
// aliases, through inheritance markers, up to the element holding the
// value, as CLDR's JSON and ICU4X take it.
const char* DateNumbersOf(Cldr* cldr, const char* locale, const char* calendar, int length);

// Prints the classical skeleton and the pattern of each semantic skeleton
// on standard input, for tools/check_datetime.py.
int PrintSemantic(const char* commonDirectory, char* errorOut, size_t errorCapacity);

#endif

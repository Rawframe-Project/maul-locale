// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Sirac Ozmen
//
// The ignorables ICU trims from the ends of a unit or compact field, which
// only the parts of a formatted number tell apart from the field.

#ifndef MLOC_NUMBER_TRIM_H
#define MLOC_NUMBER_TRIM_H

#include <stddef.h>
#include <stdint.h>

// The lengths of the ignorables at the start of well-formed UTF-8 text and
// at the end of the rest; together at most the text's length.
void mlocIgnorableEnds(const uint8_t* text, size_t length, size_t* leadOut, size_t* trailOut);

#endif

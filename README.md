<h1 align="center">Maul Locale</h1>

<p align="center"><b>Dates, money, plurals and sorting, the way each reader writes them.</b><br>
Every language CLDR describes, with the same output on every platform.<br>
Written in C. No allocation. No system calls. MIT.</p>

<p align="center">
<a href="https://github.com/Rawframe-Project/maul-locale/actions/workflows/ci.yml"><img src="https://github.com/Rawframe-Project/maul-locale/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
<a href="https://github.com/Rawframe-Project/maul-locale/releases"><img src="https://img.shields.io/github/v/release/Rawframe-Project/maul-locale?color=ff7a1a" alt="Release"></a>
<a href="LICENSE"><img src="https://img.shields.io/github/license/Rawframe-Project/maul-locale?color=565d65" alt="License: MIT"></a>
<a href="https://scorecard.dev/viewer/?uri=github.com/Rawframe-Project/maul-locale"><img src="https://api.scorecard.dev/projects/github.com/Rawframe-Project/maul-locale/badge" alt="OpenSSF Scorecard"></a>
</p>

<p align="center"><img src="docs/media/board.webp" width="100%" alt="A split-flap departure board in a dark hall. Six rows show the same day, time and price in six languages. The flaps fall row by row and the board turns to six other languages, four times: 24 in all, among them Turkish, Arabic, Japanese, Hindi, Persian, Korean, Thai, Hebrew, Georgian and Amharic."></p>

<p align="center"><a href="docs/user/getting-started.md">Get started</a> · <a href="docs/README.md">Documentation</a> · <a href="https://rawframe-project.github.io/maul-locale/api.html">API reference</a></p>

One moment and one price, in 24 languages. Every text on the board is what Maul Locale wrote for that language: the digits, the order and the calendar that CLDR gives it. In Iran the same day falls in another month. The board is rendered in Blender, and the flaps in between show texts of other languages.

Maul Locale is below 1.0: a release can still change the API, and the [changelog](CHANGELOG.md) says so when one does.

## The number picks the word

<img src="docs/media/plurals.webp" width="100%" alt="A split-flap board shows the word for days after a number in English, Polish, Arabic, Welsh, Slovenian and Lithuanian. As the number goes from 1 to 2, 3, 5, 11 and 22, the words change in each language at different numbers, and a column names the form: one, two, few, many or other.">

English has two forms, "1 day" and "2 days". Lithuanian says "11 dienų" but "22 dienos". Arabic writes two days as one word, without the number. The rules and the words come from CLDR, so a message names its forms once and the library picks the right one. Maul Locale wrote every text on this board too, and Blender drew it.

Some languages change the name itself. Turkish writes "Ayşe'ye" but "Ali'ye", and "1985'te" but "1990'da". Maul Locale writes these endings for names and numbers that are only known when the program runs, in Turkish and five other Turkic languages, Hungarian, Finnish and Korean.

## In code

```c
#include "maul-locale/currency.h"
#include "maul-locale/locale.h"

mlocData builtin;
mlocOpenBuiltinData(&builtin);
mlocDataSet data = {&builtin, 1};

mlocLocale locale;
mlocDecimal price;
mlocCurrencyFormatter money;
char text[64];
mlocOutput output = {.buffer = text, .capacity = sizeof(text)};
if (mlocParseLocale("de-DE", 5, &locale).status == mloc_success &&
    mlocParseDecimal("1249.5", 6, &price).status == mloc_success &&
    mlocInitCurrencyFormatter(&data, &locale, "EUR", 3, NULL, &money) >= 0 &&
    mlocCurrencyFormatter_Format(&money, &price, &output) == mloc_success)
{
    // text holds "1.249,50 €", output.length its bytes
}
```

## What is inside

- **Locales**: parsing, fallback, matching a user's languages to a program's as ICU does, and names of languages and regions.
- **Numbers**: exact decimals, currencies, compact forms, units in the ones each region prefers, numbers in words, and numbers read back as people type them.
- **Dates and times**: 18 calendars, time zones from the IANA database, ranges, relative times, durations, and Temporal's arithmetic and strings.
- **Messages**: Unicode MessageFormat 2, lists, and the grammatical endings above.
- **Catalogs**: translations compiled by the `mloccat` tool, with stale ones found, PO and XLIFF exchange, and pseudo-locales for testing.
- **Sorting and search**: every CLDR locale's order with ICU4C's sort keys, and alphabetic indexes.
- **Words, sentences and lines** as each language breaks them, on Maul Unicode's iterators.

It comes from one CLDR release, 49, on Unicode 18, and every part is checked against CLDR's conformance data and against ICU4C and ICU4X. Formatters are values you declare and results go into your buffers. The program passes the data, the time and the time zone. Every function is safe from any thread.

## Quick start

It builds with CMake 3.25 or newer and GCC 14 or newer, Clang 19 or newer, or Apple Clang. On Linux and macOS:

```sh
git clone https://github.com/Rawframe-Project/maul-locale.git
cd maul-locale
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build
```

Ubuntu 24.04's default compiler is GCC 13, which the build refuses ("GCC 14 or newer is required"). Install GCC 14 and configure again in a fresh build directory, since `build/` keeps the compiler it first found; then go on from `cmake --build build`:

```sh
sudo apt install gcc-14
rm -rf build && CC=gcc-14 cmake -B build -DCMAKE_BUILD_TYPE=Release
```

On Windows, add `-T ClangCL` to the first `cmake` line, `--config Release` to the second and `-C Release` to `ctest`. Visual Studio needs its component "C++ Clang tools for Windows" for that. [Getting started](docs/user/getting-started.md) covers the web.

Install it with `cmake --install build --prefix <prefix>` and use it from CMake:

```cmake
find_package(maul-locale REQUIRED CONFIG)
target_link_libraries(app PRIVATE maul-locale::maul-locale)
```

or through pkg-config as `maul-locale`. The data for locales, numbers, currencies, units, calendars and time zones is compiled in; names, date patterns, spell-out rules and collation come as data files the program loads when it needs them. [Getting started](docs/user/getting-started.md) has a first example and [Data](docs/user/data.md) explains the files.

## Platforms

Linux with GCC 14 or Clang 19 and newer, macOS with Apple Clang, Windows with `clang-cl`, and WebAssembly with Emscripten; CI builds and tests each. The public headers are C17 and C++17, so any C or C++ program can include them. The library depends only on the C standard library and [Maul Unicode](https://github.com/Rawframe-Project/maul-unicode), which the build fetches when it is not installed.

## Learn more

[Data](docs/user/data.md) · [Locales](docs/user/locales.md) · [Numbers](docs/user/numbers.md) · [Dates and times](docs/user/dates-and-times.md) · [Messages](docs/user/messages.md) · [Catalogs](docs/user/catalogs.md) · [Grammar](docs/user/grammar.md) · [Collation](docs/user/collation.md) · [How it works](docs/internals/overview.md) · [Developing it](docs/operations/development.md) · [Changelog](CHANGELOG.md)

Maul Locale belongs to the Maul family of standalone C libraries, which share one set of conventions.

## Contributing

Issues are welcome. Pull requests are accepted for issues a maintainer has approved; see [CONTRIBUTING.md](https://github.com/Rawframe-Project/.github/blob/main/CONTRIBUTING.md). The project is developed with AI coding agents, directed and reviewed by its maintainers; outside contributions follow the [AI policy](https://github.com/Rawframe-Project/.github/blob/main/AI_POLICY.md).

## License

MIT; see [LICENSE](LICENSE). Parts of the library follow other projects' code, written again in C, and some of its data and tables come from others. Each such file names what it follows, and the licenses are in [LICENSES/](LICENSES), which goes with every copy of the library.

Code that follows another project's:

- **ICU4C** (the Unicode License v3 and the ICU License): much of collation, search and the alphabetic index; number and currency parsing; spell-out; the matching of date patterns and ranges; some fields of dates and times; time zone names; units' names; language matching; sentence suppressions. The table of Umm al-Qura month lengths is ICU4C's too.
- **CLDR's own tools** (the Unicode License v3): a whole locale's name, and the generator's resolution of CLDR's inheritance.
- **Calendrical Calculations**, the Lisp code by Edward M. Reingold and Nachum Dershowitz (the Apache License 2.0): the Hebrew, Chinese, Korean, Coptic, Ethiopic and tabular Islamic calendars and their astronomy.
- **ICU4X's `calendrical_calculations`** (the Apache License 2.0): the Persian calendar.
- **Ryu** by Ulf Adams (the Boost Software License 1.0): the shortest digits of a `double`.
- **Zemberek-NLP** by Ahmet A. Akın and Mehmet D. Akın (the Apache License 2.0): the rule by which a Turkish word's final consonant softens.
- **TC39's Intl era and month code proposal** (MIT): the reference years of Chinese and Korean months.

The Gregorian day functions are Howard Hinnant's, which he gave to the public domain, and the hash is Yann Collet's XXH64, written from its specification. The generator compiles time zones after tzdb's own `zic`, which is in the public domain.

Data from others:

- CLDR's data, in `src/generated/` (the compiled-in data and the data files) and the tables taken from it, and Unihan's Hanja readings (`src/generated/hanja_finals.h`): the Unicode License v3. The Qing calendar's years 1900 to 1911 are published facts, taken as ICU4C and ICU4X list them, under the same notice.
- The Turkish lexicon's marks (`src/generated/turkish_marks.h`), from Zemberek-NLP's dictionaries: the Apache License 2.0.
- The Finnish inflection types (`src/generated/finnish_types.h`), from Kotus's word list of modern Finnish: Creative Commons Attribution 3.0.
- Test data only, not part of the library: test262's cases in `test/test262_*.inc` and in two suites (BSD 3-Clause); the MessageFormat 2 suite, ICU4C's answers and cases of ICU's language matcher test in `test/` and the benchmarks (Unicode License v3); Ryu's regression values in `test/test_decimal.c` (Boost Software License 1.0).

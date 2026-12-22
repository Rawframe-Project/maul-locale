# Maul Locale

A C library of locale data and formatting from one CLDR release: locales and matching, plurals, numbers, currencies, units, spell-out, calendars, time zones, dates, MessageFormat 2, catalogs, collation and segmentation. [overview.md](docs/internals/overview.md) explains how the parts fit, and [maul-conventions.md](docs/internals/maul-conventions.md) has the Maul family's rules. Tests, documentation and pull requests follow the [repository standard](https://github.com/Rawframe-Project/.github/blob/main/docs/repository-standard.md).

It never compromises on:

1. **Conformance.** Each part passes CLDR's data and agrees with ICU4C, and with ICU4X where it has the part. Every difference is listed with its reason in the check that keeps it.
2. **Hostile input.** Data files are validated when opened, text as it is read. No input makes it read out of bounds, loop without bound or allocate.
3. **Caller memory, no system.** No allocation, global state, file, clock, environment or process locale.
4. **Same bits everywhere.** Integer arithmetic only.
5. **Speed.** The target is the faster of ICU4C and ICU4X on the same inputs ([performance.md](docs/internals/performance.md#the-bar)).

## Commands

```sh
tools/check.sh quick                            # what the pre-push hook runs; builds nothing
tools/check.sh changed                          # adds clang-tidy and the suites a change reaches
tools/check.sh pr                               # what the pull request check runs, but the CLDR checks
tools/check.sh full                             # the CLDR, tzdb and Unihan checks included
cmake --preset linux-clang-20-asan && cmake --build --preset linux-clang-20-asan
ctest --preset linux-clang-20-asan -R '^number$'  # one suite; each is test/test_<name>.c
```

CI is the full check: before a push, run the tests the change reaches, not a whole tier. [updating-data.md](docs/operations/updating-data.md) says how to regenerate data, and [oracles.md](docs/operations/oracles.md) how to run the oracles.

## What to know before a change

- **Generated and external files.** `src/generated/` is written by `tools/mlocgen` and `tools/gen_*.py`; `tools/external/` is third-party data exactly as published. Fetched CLDR, tzdb and Unihan sources never enter the tree.
- **The data version.** `MLOC_DATA_FORMAT_VERSION` moves with a layout or with what a validator accepts, never with the library version. A change of the format or of a code table means regenerating every data file ([data.md](docs/internals/data.md#versions)).
- **Validators read their own unit only.** A check that spans units belongs where a formatter is made.
- **Locales are canonicalized by the caller.** Only `mlocParseLocale` and `mlocCanonicalizeLocale` replace aliases.
- **Fallback chains** come from `locale_fallback.c` alone; never truncate a locale id (`zh-Hant` falls back to root, never to `zh`).
- **Generator over runtime.** `mlocgen` compiles patterns and rules; the library never parses one at run time.
- **Opaque structs** are `uint64_t` arrays whose size is ABI.
- **Shared family files.** A file that also exists under `maul/files/` in the organization's `.github` repository, or that `maul/libraries.txt` there names for this library, is synced from it. Change it there first.

## Testing

- A behavior change is proven by the conformance check or oracle that covers it ([conformance.md](docs/internals/conformance.md)), not by a hand-written expectation. A new or removed departure updates its exceptions file and that page.
- `WHITEBOX` suites are for a data layout or a validator no public call reaches.

## Pull requests

Scopes: `data`, `locale`, `names`, `decimal`, `plural`, `number`, `currency`, `unit`, `spellout`, `list`, `calendar`, `zone`, `ixdtf`, `datetime`, `relative`, `duration`, `message`, `grammar`, `catalog`, `collate`, `search`, `index`, `segment`, `generator`, `mloccat`, `oracle`, `bench`, `build`, `family`.

Callers store formatted text, sort keys, compiled messages and data files. So a change that gives existing inputs a different result or refuses stored bytes is breaking like an API change, a new CLDR or tzdb release included: `!` in the title, and a last paragraph `BREAKING CHANGE:` that says what a program must do.

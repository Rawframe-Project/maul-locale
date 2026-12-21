# Collation

The root collation, tailorings, the compare paths, sort keys, search and the alphabetic index. Runtime sources: `src/collat*.c`, `src/nfd_stream.c`, `src/search*.c`, `src/index*.c`; generator: `tools/mlocgen/collation_*.c`, `trie_gen.c`, `index_gen.c`. The order and keys are ICU4C's; the data is built here from CLDR, never taken from ICU.

## Contents

- [Data](#data)
- [Reading text](#reading-text)
- [Comparing](#comparing)
- [The fast Latin table](#the-fast-latin-table)
- [Tailorings](#tailorings)
- [Sort keys](#sort-keys)
- [Search and index](#search-and-index)
- [Kept differences](#kept-differences)

## Data

`collation.mloc` holds the root unit and a delta unit per tailoring (locale and type). The root is built from CLDR's `FractionalUCA.txt`, read as ICU's `genuca` reads it; Han and unassigned code points get the weights ICU computes for them. Elements are 64-bit in ICU's layout (primary in the high half). Lookups go through a code point trie of 32-bit values (`src/code_point_trie.h`) in ICU's shape but not its bytes: offsets are 32-bit, so no index needs ICU's 18-bit packing, and equal blocks are shared but not overlapped. A trie value is ICU's CE32: a simple element, or a tag for an expansion, contraction, prefix, offset or the implicit weight, ICU4X's subset of tags.

The data holds the canonical closure, as ICU4C's does: the root keeps `FractionalUCA.txt`'s mappings of precomposed characters, and each tailoring maps the strings canonically equal to its own (below). Only Hangul syllables, which the iterator splits into jamo, and surrogates are left out. The closure is what lets the iterator read text that is already FCD as it is (below). The script table for reordering, the compressible lead bytes and the unsafe-backward ranges are sections of each unit.

A tailoring whose rules give reorder codes also stores the reordering they make: the generator makes it over the root's script table with the runtime's own `mlocCollationMakeReorder`, and making a collator copies it instead of making it again. Its validator checks its shape (the range count, the low bits of the boundary, the range limits rising) but cannot compare it with the codes, since a validator reads its own unit only and the script table is the root's; `test_collation_data` compares every stored reordering with the one the root makes.

## Reading text

The iterator reads text as ICU4C's FCD iterators read it with normalization on, whatever `kk` asks (`fcd_stream.c`). Text that is already FCD is given as it is, a code point at a time, with its first and last combining classes, and the trie looks the code point up: the canonical closure in the data gives a precomposed character the elements of its NFD. A code point below U+00C0, or Han, needs no class lookup. Where a code point's last class meets a following code point's first class above it, or at a Tibetan composite vowel (U+0F73, U+0F75, U+0F81), the segment from there to the next code point whose first class is 0 is checked as ICU4C's `nextSegment` checks it. If it is not FCD, it is given as its NFD through `nfd_stream.c`. Hangul syllables are always given as their jamo.

`nfd_stream.c` gives a text's NFD in a window of 64 code points, from Maul Unicode's decomposition and combining classes: a starter and its marks, sorted. A longer run of marks is given in windows, in passes over the run's bytes, one per combining class present, so a segment is exactly NFD with no allocation and no limit. The identical level and the search pattern's NFD read it directly. Ill-formed bytes are U+FFFD, one per maximal ill-formed subpart. UTF-16 goes through the same streams with its own decoder, a lone surrogate as U+FFFD, so both forms of a text always collate alike.

Canonically equal texts collate alike wherever the closure is complete, which it is for every composite. Like ICU4C's, it is not complete for a few strings in which a composite ends a contraction: such a string is mapped when its rule is added, and a later rule can change what its NFD gives. bo, lt, se, vi and zh's unihan type have such strings, and the library reads them as ICU4C does, not as their NFD.

## Comparing

The general compare (`collation_compare.c`) goes level by level and buffers nothing: a level the one before leaves equal reads both texts again from the start, since most compares end at the first level. Shifted handling, backwards secondaries (French), case first and the case level, numeric ordering and reordering apply as ICU's `CollationCompare` applies them; with nothing buffered, each level applies the shifting again to the stream it reads.

Both compare paths start after the texts' identical prefix, backed up to a code point's start and over unsafe-backward code points (those a contraction or prefix could join with what precedes), so a shared prefix costs a byte compare. The general path's iterators get the prefix's last code points as history for prefix rules. The skip is not taken when shifted or with backwards secondaries, where the prefix can still change the order.

## The fast Latin table

ICU4C compares common Latin text through a table of mini elements, which is why it compares several times faster than ICU4X. The generator builds ICU4C's table and format, version 2, for the root and each tailoring, as ICU's builder does, but from the general compare's elements over NFD (é is e and U+0301, merged into one mini element). The fast compare reads it first and bails out to the general compare on anything it cannot answer. A tailoring whose table equals the root's says so instead of storing it. `fuzz_collate_fast` checks that the two paths agree on every input.

## Tailorings

The builder (`collation_builder.c`, `collation_weights.c`, `collation_rules.c`) follows ICU4C's `CollationBuilder` and `CollationWeights`: the rule parser reads rule strings as ICU's parser does, resets and relations insert nodes into lists over the root's elements, and the weight allocator gives the shortest weights between their neighbors within each level's byte limits. Each tailored string is stored in NFD with its canonical closure, as ICU's `addWithClosure` and `closeOverComposites` make it (`collation_closure.c` gives the pieces): the FCD strings canonically equal to the string and its prefix, the strings a composite ending it makes (`addTailComposites`), and every composite whose NFD's elements now differ from its own. A string is FCD when its code points' NFDs, joined, are its NFD, so its canonically equal FCD strings are the ways to cut its NFD into single code points' NFDs. A mapping that would hold more elements than an expansion can is left out, as ICU leaves it. A tailoring is a delta unit whose trie falls back to the root's, so the runtime looks a code point up in the tailoring, then the root.

Every collation type of every CLDR locale is built in CI and its answers compared with ICU4C 79's (`conform_collation_builder` with an expected hash), and every tailoring's unit is read back through the runtime iterator. The same check proves the closure: through the builder, every composite gives the elements of its NFD. It counts the mappings' strings and random strings in FCD that do not, which ICU4C's closure leaves too: a string a composite ending a contraction makes is mapped when its rule is added, and a later rule can change what its NFD gives (bo's subjoined letters before their own relations).

## Sort keys

Keys are ICU4C's bytes for every text and option (`collation_key.c`): compressed primaries, common-weight runs, the case level in nibbles, backwards secondaries reversed per segment, the identical level as BOCSU over the NFD. Each level writes into the caller's bytes, a backwards segment reversed in place. The first pass keeps up to 128 of the text's elements on the stack, and the later levels read them back. A text with more elements is read again for each level, so nothing is allocated. When the room is too small the length is still counted.

The collation version is an XXH64 of the root unit's bytes seeded with the key format, joined by the tailoring's hash, computed when the collator is made. Any change to the data the collator reads changes it; the options do not, as in ICU, since the caller keeps them with the keys.

## Search and index

Search (`search*.c`) follows ICU4C's `usearch`: processed elements as `UCollationPCE` makes them, ICU's match boundary rules (grapheme clusters, the mid-cluster rule, the identical check), forward and backward, as a stateless pair of calls where ICU keeps an iterator. Grapheme boundaries at any position come from Maul Unicode's grapheme iterator started at the nearest code point before the position that no rule reads back past.

The alphabetic index (`index*.c`) follows ICU4C's `AlphabeticIndex`. The generator resolves each locale's initial labels once (its index exemplars, else its exemplars with the synthesis and case mapping ICU applies) into a unit per locale key; the run time filters them over the collator and builds the buckets into caller memory. A build weighs each label and script boundary once (its first primary weights at the index's primary strength) and orders them by those weights, comparing texts only where the weights cannot tell; each bucket keeps its boundary's weights, so finding a name's bucket weighs the name once where the fast Latin compare does not serve it, instead of comparing it with a script's boundary, a contraction of U+FDD1 that a compare reads slowly. Labels follow CLDR's chain, where ICU4C falls back to the bundles it ships: ICU4C gives `az-Arab` Azerbaijani's Latin labels, which CLDR's chain never reaches from an Arabic-script locale.

`fuzz_search` and `fuzz_index` drive both through the public calls.
- `fuzz_search` searches random patterns and texts forward and backward, in UTF-8 and in UTF-16. The two forms must agree, and bytes that are not UTF-8 must still give a match within the text or a refusal.
- `fuzz_index` builds indexes with random options and special labels, then finds random names in them.

## Kept differences

- **Han order:** CLDR's root and its conformance files order unified ideographs by code point; ICU4C's default data orders them by radical and stroke. The library follows CLDR, as ICU4X does, so keys holding Han differ from ICU4C's in those primaries; the `unihan` types order by radical and stroke.
- **Fast compare and keys:** in three cases ICU4C's fast compare and its keys disagree with each other (superscript digits under a digits-after reordering, U+FFFE's quaternary under shifted, a shifted identical prefix); the library follows the keys.
- **Lone surrogates** read as U+FFFD where ICU4C weighs them as themselves, and a position inside a surrogate pair counts as its first unit in search.
- **Private-use collation types** read as none, where ICU refuses them.
- **A search that reaches the text's end** finds no match there. ICU4C compares the pattern with its end marker (`UCOL_PROCESSED_NULLORDER`) as if it were an element of the text; under the any-base wildcard, a pattern of marks alone skips every element against it, so a backward search gives an empty match before the first character, where the bounds allow one, and otherwise goes on for ever. A forward search reaching the end does not return at all. The library stops at the end in both directions; an empty match against a real element of the text is given as ICU gives it.
- **Marks alone skipped against the first element read** are no match there, and the search goes on to the next element. Such a match would end at the element before the first, which does not exist; ICU4C reads it through a null pointer and crashes.
- **An empty text** is searched like any other and holds no match (`mloc_errorNotFound`); ICU4C's `usearch_openFromCollator` refuses a text of length 0 (`U_ILLEGAL_ARGUMENT_ERROR`).

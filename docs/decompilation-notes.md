# Decompilation and recovery notes

Related load-bearing docs: [PRET_STANDARDS.md](PRET_STANDARDS.md) defines
acceptable recovered C, [AGBCC_CODEGEN.md](AGBCC_CODEGEN.md) and
[COMPILER_HINT_CLEANUP.md](COMPILER_HINT_CLEANUP.md) explain recurring codegen
mechanisms, [PRET_AUDIT.md](PRET_AUDIT.md) tracks current mechanical findings,
[SCORE_METRIC_CRITERIA.md](SCORE_METRIC_CRITERIA.md) explains how finished
work and deferrals are judged, and [AGENT_ENVIRONMENT.md](AGENT_ENVIRONMENT.md)
describes how the documentation funnel fits together.

This document preserves the detailed technical findings, recovery history,
asset provenance, measurements, and implementation references that were
previously kept in the project README. The main README is now a practical
setup and tool guide.

Some historical entries describe forced-register experiments that predate the
current PRET standard. They are retained as investigation records, not as
approved techniques. Any matching C that still depends on those constructs is
listed by `make pret-audit` and must eventually be rewritten as natural C or
returned to assembly with its readable candidate kept under `src/nonmatching/`.


A work-in-progress GBA decompilation with a byte-identical ROM rebuild.
The normal build uses only checked-in source assets. The original ROM is an
optional local verification input and is not supplied by the project.

```sh
make -j4
make compare
```

Expected SHA-1: `5ed178bfbdf459867d64e5b91a9d9c72654e4051` (16,777,216 bytes).
`make compare` checks every ROM byte when `baserom.gba` is present. `make`
prints linked ROM, EWRAM, and IWRAM usage after the build. The RAM report combines
linked sections with `ram_layout.json`, which accounts for the game's fixed
IWRAM objects and all seven EWRAM heap arenas. `tools/ram_snapshot.py` measures
live allocations and fragmentation from emulator EWRAM/IWRAM dumps; see
`docs/ram-layout.md`.
ROM usage counts occupied content rather than the padded file length. Runs of
at least 32 identical `00` or `FF` fill bytes, plus cartridge address space
beyond the image, are reported as free capacity.
`make test` runs the host-side unit suite, `make test-english` runs its English
subset, and `make ci` builds both `mar.gba` and `mar_english.gba` before running
the same tests used by GitHub Actions. ROM-dependent source round-trip tests are
skipped in public CI and run automatically on a local checkout with
`baserom.gba`.

**Toolchain.** arm-none-eabi binutils for assembling and linking, and **agbcc**
for C. agbcc is the period compiler preserved by the pret projects, and it is
required rather than preferred: modern GCC allocates registers differently for
identical source, so C only reproduces the original bytes when agbcc compiles
it. Build and install it once:

```sh
git clone https://github.com/pret/agbcc && cd agbcc
./build.sh && ./install.sh /path/to/this/project
```

That places the compiler and its headers/libraries under `tools/agbcc`, which
is a local installation excluded from Git. Project headers in `include/`
remain source files and should be committed. Sources are preprocessed with
`arm-none-eabi-cpp`, compiled by agbcc, then assembled, because agbcc is a cc1
only. Python tools use the standard library.

## Published documentation

[Wiki](https://github.com/name1esshero/Marchen-Awakens-Romance/wiki) ·
[Interactive galleries and reports](https://name1esshero.github.io/Marchen-Awakens-Romance/).
The wiki holds documentation; the separate `gh-pages` branch holds viewing
copies and historical audit snapshots. Local `reports/` and gallery HTML
are ignored outputs. Editable graphics, sound, translations, manifests, and
their generators remain tracked here.

On a fresh checkout, `make docs-fetch` restores missing published report and
gallery outputs without replacing existing files. `make galleries` regenerates
galleries from the current editable manifests without extracting assets.
`make site` stages a complete site in `build/site` and wiki pages in
`build/wiki`, checking HTML links and animation frame references. It does not
publish. See [publishing instructions](../tools/site/README.md).

## Map editor

![The map editor opening a field, changing pages, and playing a moving event object](media/map-editor.gif)

This GIF is built from screenshots of the real editor running in Chromium. It
shows a field opening, the Map/Collision/Connections/Events pages, and the Play
button previewing a decoded 32-frame `SprMove` command.

Run `make map-editor`, or `py tools/map_editor/server.py` on Windows.
The server automatically opens the editor in your default browser;
`--no-browser` disables this. The full URL is also printed in the terminal.
The basic workflow is:

1. Choose a map on the left. Use the mouse wheel over the map to zoom, drag the
   scrollbars to pan, or press **Fit whole map**.
2. Choose **Map** to paint visual tiles, **Collision** to inspect or paint raw
   tile attributes, **Events** to inspect objects and run decoded commands, or
   **Connections** to preview fields loaded by scripts.
3. In Events, choose a script and press **Play**. Literal sprite positions and
   movement targets animate with the extracted game frames. Unresolved runtime
   values are counted and shown instead of being guessed.
4. Press **Save sources**, then run `make` or `make english`. The editor writes
   reviewable JSON source overrides; it never edits the ROM directly.

The editor supports 49 field and special-scene maps, a visual tile selector,
palette banks, flips, layer visibility, raw attributes, draggable literal
events, undo/redo, and source saves. Plane 0 is shown above plane 1 by default,
matching the recovered BG0/BG1 setup. Numbered maps link their same-name,
spawn, character-event, and history-event scripts; inferred filename links are
labeled. The current catalog covers 113 field loads, 201 sprite resources,
1,690 sprite properties, and 78 sprite moves.

Dynamic register values, script branches, creating new events, and complete
warp semantics still require more engine decoding. See the
[plain editor guide](../tools/map_editor/README.md), the
[map editor roadmap](map-editor-roadmap.md), and the
[sprite rendering trace](sprite-rendering.md) for the verified details and
remaining work.
The verified [script source language](script-language.md) and
`scripts/source/example.json` compile JSON control flow and native calls into
standalone SPC files with rebuilt FUNC relocations.

## Browse the recovered assets

[Graphics folder guide](../graphics/README.md) · [Named background art](https://name1esshero.github.io/Marchen-Awakens-Romance/graphics/backgrounds/index.html).
The frame manifests retain 9,252 records while sharing 6,627 distinct PNG
sources. Consolidation removed 2,625 identical copies and 104 redundant
palette sidecars; named palettes remain authoritative.

- [Character animations](https://name1esshero.github.io/Marchen-Awakens-Romance/graphics/battle/characters/index.html): 2,498 editable frames.
- [Battle effects](https://name1esshero.github.io/Marchen-Awakens-Romance/graphics/battle/effects/index.html): 4,817 editable frames.
- [UI, item art, and panels](https://name1esshero.github.io/Marchen-Awakens-Romance/graphics/ui/index.html): 1,937 editable frames.
- [152 dialogue portraits](https://name1esshero.github.io/Marchen-Awakens-Romance/graphics/portraits/index.html): original resource names,
  all expressions, and links to their palette banks.
- [84 icon frames](https://name1esshero.github.io/Marchen-Awakens-Romance/graphics/icons/index.html): `ICON` and `ICONMINI`, 42 each.
- [1,734 named sprite previews](https://name1esshero.github.io/Marchen-Awakens-Romance/reports/sprites/index.html): first frame of each
  named group's first animation, assembled using its actual cells and palettes.
- [Graphics audit and colored tile previews](https://name1esshero.github.io/Marchen-Awakens-Romance/reports/graphics/index.html).
- [Font preview](../graphics/fonts/preview.png), [editable font sheet](../graphics/fonts/font.png),
  [Unicode-labelled glyph index](../graphics/fonts/glyphs.tsv).

Preview frame composition reproduces stored cell positions and ordinary flip
bits. Runtime affine transforms, animation playback, and priority behavior
have not been checked against an emulator.

## Editable build sources

| Content | Edit here | Notes |
|---|---|---|
| Portrait pixels | `graphics/portraits/F*.png` | 152 individual 64×64 indexed PNGs |
| Icon pixels | `graphics/icons/ICON_*.png`, `ICONMINI_*.png` | Individual indexed frames |
| Assembled character/effect frames | `graphics/battle/*/frames/*.png` | Indexed, transparent, original cell palettes |
| Assembled UI frames | `graphics/ui/frames/*.png` | Includes item art and portrait resources |
| Individual sprite cells | `graphics/battle/*/cells/*/*.png`, `graphics/ui/cells/*/*.png` | Complete pixels, including occluded layers |
| Animation and layout tables | Each sprite category’s `source/*.json` | Groups, animations, frames, cells, and container metadata |
| Sprite palettes | Each sprite category’s `palettes/*.pal` | 762 original 16-color BGR555 banks |
| Background tile pixels | Paths in `assets.json` marked with `archive_name` | 104 named KCG/TCG resources |
| Background palettes | `graphics/palettes/*.pal` | 105 named KCL/TCL members |
| Font pixels | `graphics/fonts/font.png` | 8×8 glyphs, 1bpp, 32 slots per row |
| Script strings | `text/nfp/*.SPC.txt` | All 334 named SPC members, compressed and uncompressed |
| Tilemap entries | `graphics/tilemaps/nfp/*.TSC.bin` | 90 named members, one 32x32 screenblock each |
| Map data | `maps/nfp/*.KMP.bin` | 193 named members; internal layout not yet decoded |
| Matching C | `src/*.c` | Addresses and occupied ranges in `src/decompiled.json` |

Keep PNG dimensions and palette indices intact. Sprite PNG palette colors are
viewing aids; edit the linked `.pal` file to change the actual ROM colors.
Portrait and icon edits are merged into SYSTEM.NCD; unchanged copies do not
mask changes to individual cell images. Incompatible edits to shared bytes are
rejected. Shared sprite tiles and palette banks can affect multiple images.

The animation galleries run locally without a server. Playback FPS is a preview
control; stored frame durations are displayed without claiming exact game timing.
Run `python3 tools/scenes.py extract` to regenerate the galleries; existing frame
PNGs with authored edits are preserved; unchanged views refresh from the cell sources. Frame edits must stay within existing cells and use their
palette indices. Edits that cannot be represented because of overlapping or
shared tiles are rejected; use the individual cell images for those changes.

Builds stage files under `build/` and do not overwrite source art. Every PNG
is converted and compressed with the matching VRAM-safe encoder. Timestamp or
display-palette changes cannot alter pixel indices. Compressed pixel edits
must fit the original reserved span. Intentional pixel, palette, or Japanese
text edits change the ROM; comments alone do not.

NCD containers are compiled from individual PNGs, palettes and readable JSON
tables; no original NCD or large tile-sheet image is a build input. The font
currently retains its original `.nft` header source. Files under
`reports/` and contact-sheet/preview PNGs are inspection artifacts, not editable
ROM inputs.

## What was recovered

The initialization code registers `MAR.NFP` at ROM `[0x1C0920, 0xF28410)`.
Its `NFP2.0` directory contains 830 members. Each directory record has a
12-byte filename and a 32-bit archive-relative offset. Directory counts and
table access are recovered from `0x0807AAD0`, `0x0807AB08`, `0x0807AC28`, and
`0x0807AC3C`; `tools/nfp.py` validates the directory and member boundaries.

The three `NCD` containers contain 32,265 sprite cells. Frame viewers assemble
cell centers into top-left bounds using the engine’s half-size offsets, fixing
detached parts on mixed-size sprites; original cell records remain unchanged. Their source-level build
is documented in [the graphics guide](../graphics/README.md). The old
`graphics/ncd` directory has been removed. Their group, animation,
frame, cell, palette, and tile tables are resolved by `0x0807B96C`. The palette
lookup at `0x0807BAF8` uses `cell.paletteIndex * 32`; the following graphics
lookup uses `cell.tileIndex * 32`. Every cell's geometry and palette index
validates, and the maximum referenced tile end exactly matches each NCD member
boundary. See [include/ncd.h](../include/ncd.h) and
[tools/ncd.py](../tools/ncd.py). The former `src/nonmatching/ncd.c` contained
three standalone format-navigation examples with no corresponding ROM entry
points or callers. It was removed from the nonmatching backlog rather than
misrepresenting host-side reference code as an unfinished game function.

All 105 KCL/TCL palette members and all 762 NCD palette banks round-trip to
BGR555 without losing bits. Backgrounds may select multiple banks; the gallery
exposes bank variants instead of asserting one palette for an entire tile
sheet. Five 8bpp TCG previews place their palette at index 192 based on the
observed pixel-index range; this placement is marked as inferred in the manifest.

### The old raw graphics folder

`graphics/raw` was generated by a statistical detector, not a resource parser.
Its 300 PNGs included map bytes, animation tables, and tile-pool fragments,
including fragments starting halfway through a tile. Those images and seven
false LZ77 image detections have been removed with `reports/graphics/legacy`.
Their hashes, classifications and manifest records remain in
`reports/graphics/retired-scan.json`; they are not build inputs. Future heuristic
extractions report JSON candidates without creating image/source files.

The 104 named KCG/TCG resources use archive filenames. Of these, 91 now build
from 158 assembled image layers under `graphics/backgrounds`, using decoded
KMP dimensions, tile indices, flips and palette banks, or affine TSC byte indices. The remaining 13 retain
tile-sheet sources under `graphics/tilesets` pending other map profiles. See
[the mapped-image guide](../graphics/backgrounds/README.md). The previous
sprite/tilemap labels were shape guesses.
Run `python3 tools/audit_graphics_sources.py` to account for every active PNG
and detect missing, untracked or misfiled sources. Unknown map fields and
unclassified bytes outside named resources remain unresolved.

## Font and charmap

`FONT.NFT` begins at ROM `0x7BA990`. Its 96-byte header/palette area is followed
by exactly 63,872 bitmap bytes: 7,984 slots × 8 bytes. There are 950 deliberately
blank slots. The extracted font ends at `0x7CA370`, exactly the next archive
member boundary; unrelated data is not attached to the font image.

[char­map.txt](../charmap.txt) documents the engine reader, full glyph mapping,
private codes, and fallback behavior. [engine_charmap.tsv](../graphics/fonts/engine_charmap.tsv)
contains all 65,536 16-bit inputs. `tests/test_font.py` executes the original
THUMB mapping routine and verifies every result against the readable port.
The private codes `F056` and `F040` select Ä and heart glyphs. Text files retain
these as `<F0><56>` and `<F0><40>` so the ROM bytes are preserved.

Full-width Shift-JIS Latin characters select the clean Latin glyphs seen in
the preview. Single-byte ASCII uses a different index formula; the tools do
not silently substitute full-width input. The glyph mapping is complete;
the dialogue reader at 08011AF4 interprets Cxxxx as ink/shadow colors and
Txxxx as delay. Ordinary ASCII is skipped on that path. See the
[English layout notes](../text/translation/README.md).

## Text and translations

[Browse scripts with English comments and portrait references](https://name1esshero.github.io/Marchen-Awakens-Romance/reports/text/index.html).
The browser sorts records by CODE offset and links exact portrait resource IDs;
it does not reconstruct branches or infer which portrait is currently displayed.
Regenerate it after annotation changes with `python3 tools/text_gallery.py`.

`text/nfp` contains 8,640 conservatively detected, length-framed string records
from all 334 named scripts. This includes 1,021 records missed by the older
compressed-only/standard-Shift-JIS extraction. A `0x10` opcode, 16-bit length,
and exact single terminator establish each candidate's framing. This is not
claimed to be a complete bytecode disassembly; some strings are resource names
or other internal literals rather than dialogue.

Record addresses are CODE-local opcode offsets. Two spaces followed by `//`
introduce a comment; original trailing spaces before those two separators are
significant. English annotations use `// EN:`; unresolved translations retain
`// TODO:`. ASCII literals have separate `// LITERAL:` notes and are not counted
as translated dialogue. Names are transliterations, not asserted official
localization spellings.

All **5,562 translatable records in the current named-script extraction** now
have reviewed English mappings; **zero remain pending**. Two mappings explicitly
omit the Japanese object particle, which has no English equivalent. Another
3,073 records are ASCII literals and five contain formatting only, accounting
for all 8,640 extracted records across 334 scripts. This completes annotations
for this extraction, not proof that every ROM string has been found or that the
English runtime covers every screen. The detailed counts are generated in
[reports/text/audit.json](https://name1esshero.github.io/Marchen-Awakens-Romance/reports/text/audit.json). Reviewed exact-string
translations shared across scripts are maintained in `text/translation/english.json`.
Scene-specific wording is maintained in `text/translation/scripts.json`, keyed by
the original SPC filename; these entries override shared wording only in that
script. Keep sentence fragments here to avoid changing unrelated dialogue. Run
`python3 tools/translate_comments.py` to apply them without changing Japanese.
Legacy `text/scrp_*.txt` files are retained for reference; edit `text/nfp` for
script changes. Loose ROM text outside named sources uses `text/script_*`;
executable-region UI prompts recovered for the English runtime live in
`text/runtime_strings.txt`.

ÄRM names/descriptions and consumable/material text are fixed-layout data
tables rather than scripts. Their complete editable sources are
`text/arm_definitions.txt` (445 records) and `text/item_definitions.txt`
(13 records). `python3 tools/definition_text.py` verifies every populated name
and description against its exact record field. All 916 populated fields have
English mappings, including the ÄRM Select names and descriptions.

## Decompilation status

The provenance audit verifies **1,839 source-compiled C ranges (230,679
bytes), 32.17% of the project's code** (compiled C plus still-raw assembly;
sound-sample PCM data already excluded); each declared range is linked from
its expected object and matches the Japanese ROM. This is a code-only
metric, not a percentage of the ROM image: most of the ROM is graphics,
audio, text, and map data that was never assembly, and asset progress is
tracked separately, per asset type, in the sections below. Both counts are
point-in-time snapshots that drift as new functions are decompiled -- run
`python3 tools/audit_provenance.py` for the current figures, and treat
dated entries later in this file and in [PRET_AUDIT.md](PRET_AUDIT.md) as
the record of what changed since. Recent
batches decode the save block, CRC-32 validation, asynchronous SRAM write and
load/verification paths, MusicPlayer2000 sound routines including the complete
four-channel PSG update loop, script-facing player transitions, instrument
banks, song tables, song headers, all 280 recovered song-track arrays, sprite
resource allocation, affine transforms, and sprite
interpolation work arrays. The map work also identifies the generated-map
connection attribute classes and their north/east/south/west mask bits.
Equivalent C candidates that made agbcc choose different instruction bytes
were rejected from the manifest. This is a verified function count, not a
percentage of all game code. Earlier batches include eight list helpers, the `SprSet` and `SprGet`
native adapters, and 13 item-table accessors. Item names and descriptions are
identified; other fields retain offsets until their gameplay meaning is
verified. List tests cover insertion and removal at every list position, and
item tests cover the 128-byte record layout, signed fields, and ID narrowing.

The next batch adds five input helpers (256 bytes), two packed-bit helpers
(72 bytes), and four RNG routines (68 bytes), all compiled from C. Input tests
cover all 1,024 hardware key combinations and pressed-bit consumption; RNG
and bitset tests check fixed sequences and byte boundaries. English dialogue
pagination now calls the named input API. See [input and random behavior](input-and-random.md).

Heap construction and three byte utilities now add six more matching functions
(232 bytes). The allocation search itself remains assembly. The 32-bit heap
test covers rounding, block metadata, default-heap publication, allocation
failure, and unsigned size overflow. See [heap and byte utilities](heap-and-byte-utils.md).

Task-manager initialization, destruction and counting, an alternate list insertion
helper, and archive initialization/shutdown add six matching C functions (276
bytes). The 32-bit lifecycle test checks node ownership, traversal while freeing,
list links, mount-table allocation and state clearing. See
[task and archive lifetime](task-and-archive-lifetime.md).

The consolidated `src/task_manager.c` contains task-manager lifecycle,
two task-creation helpers, the public creation wrapper, and the scheduler. The
helpers append to a priority queue or insert before an existing task. Tests
cover header and payload initialization, optional completion words, queue links,
allocation failure, removal before/after callbacks, and tasks appended during
the current pass.

Four archive mount helpers add 152 bytes of matching C in
`src/nfp_mount_helpers.c`: active-name lookup, uppercase-name assignment,
unmounting and active-slot counting. Unmount preserves the archive pointer,
size and name; it only clears the active flag.

Task completion, three archive convenience entry points, and adjacent list
reordering add another five matching functions (224 bytes). The archive APIs
provide name-based member counts, index-based opening, and archive/member-name
index lookup. Tests cover their distinct missing-archive and missing-member
results as well as task-state transitions and adjacent link reordering.

Eight sprite-engine state helpers add 264 bytes of matching C. They allocate
and address 8-byte OAM work entries, read and write three indexed boundaries,
and expose the signed state fields at offsets `0x610` and `0x612`. Unknown
field meanings retain offset-based names. See
[sprite rendering evidence](sprite-rendering.md).

Eight more sprite-engine helpers add 224 bytes of matching C. They manage a
16-byte resource record and its signed handle, expose the renderer's 16-bit
flag field at `0x20C`, and read or write its 16-by-4 byte counter table at
`0x1CC`. Behavior tests cover conditional resource release, handle truncation
and sign extension, individual flag changes, mask-valued flag tests, and
counter indexing.

Three resource-group lifetime helpers add another 152 bytes. A 16-entry binding
table at `0x14C` keeps signed-byte back-references into resource-owner records.
Its recovered routines release those references and maintain four saturating
reference counters per group, automatically releasing a binding when a counter
falls to zero.

Seven typed resource-table accessors add 396 bytes of matching C. They expose
the renderer's 32-byte resource descriptors and traverse indexed 16-, 8-, 8-,
20-, and 32-byte records without opaque pointer arithmetic at their call sites.
The neutral level names remain until the NCD fields using each table establish
their final animation or graphics roles.

Twelve renderer buffer and copy-callback helpers add 208 bytes of matching C.
Six get or set the three buffer pointers at state offsets +4, +8 and +12. Two
callback pairs at +`0x620` and +`0x624` accept custom transfer functions and
restore their own `CpuCopy` wrappers when passed null. This is the first 12 of
the current 100-function decompilation batch. Two higher-level transfer helpers
bring the batch to 14 functions: one copies an arbitrary count of 32-byte
records into buffer +8, while the other copies one 32-byte record into buffer
+12 through their independently configurable callbacks.

Eight more renderer-mask helpers bring the active batch to 22 functions. They
set, clear and test individual bits or replace the complete 32-bit masks at
state offsets +`0x10` and +`0x14`. Whole-mask setters preserve the original
binary behavior: zero clears the mask and any nonzero value fills it with ones.

Three leaf helpers and the NCD shallow-clone routine brought the active batch to
26 functions. The leaf helpers address 32-byte OAM work records, calculate
storage for `count + 1` records, and divide 65,536 by a sign-extended 16-bit
value. The clone copies all 52 bytes of an NCD runtime sprite and then sets its
two-bit copy mode to one; recovering it also corrected the byte-`0x27` layout.

The completed 100-function batch also contains NCD resource registration and
deep cloning. Registration resolves the container's six relative table offsets
and allocates one signed binding slot per palette. Deep clones allocate and copy
their own per-cell handle arrays, distinguishing them from shallow mode-one
clones.

Procedural-map state, native field/layer commands, and inventory-facing map
adapters now live together in `src/mapping.c`. The generator routines
identify the generator's private RNG and its state block at engine offset
`0x1304`, including six working pointers, three indexed tables, two signed
coordinate arrays, per-direction values, and four signed four-component
vectors. Names retain offsets where caller analysis has not established the
game-level meaning. See [map generation and script bytecode](map-and-script-runtime.md).

Sixty-four bytecode routines now live in `src/script_bytecode.c`. They decode
little-endian operands, advance the instruction cursor, operate the VM's stack,
resolve variables through the remaining operand resolver, and implement jump,
call, return, switch, assignment, arithmetic, and bitwise commands. This turns
the central script operations into editable C while preserving every original
instruction byte.

Seven more native-script routines now expose random range generation, RNG
seeding, integer parsing, string comparison and length, and right/substring
extraction. Thirty-six accessors in `src/game_state.c` describe the signed and
unsigned fields around main-state offsets `0x4240..0x42C4`. Another 28 routines
in `src/runtime_buffers.c` expose the secondary allocation's buffers, scalar
fields, and its 1,672-byte indexed record stride. Offset-based names remain
until their callers establish stable gameplay meanings.

**The build compiles C with agbcc**, the period compiler the pret projects
preserve. This is what lets ordinary C reproduce the original instruction
bytes: modern GCC allocates registers differently for identical source and
will not match. Installed under `tools/agbcc`, and the effect is immediate.
`NfpGetArchiveBase` matches instruction for instruction, literal pool
included, where modern GCC differed on two counts in every function:

| | agbcc / ROM | modern GCC |
|---|---|---|
| Leaf prologue | `push {lr}` | `push {r4, lr}`, saving a register it never uses |
| `index * 24` | `((i * 2) + i) * 8` with shifts | load 24, then `muls` |

The current manifest declares 1,547 linked ranges: 1,537 compiled-C ranges and
ten BIOS inline-assembly wrapper ranges. Compiled C owns 204,767 bytes, including
functions, typed tables, literal pools, and alignment, or 1.2205% of the complete
16 MiB ROM. This whole-ROM figure is the authoritative progress percentage: code,
data, assets, and padding all count in its denominator. The audit also reports a
narrower 29.0099% assembly-provider diagnostic to show conversion progress within
the remaining `asm/code` and compiled-C body, but that is not the headline score.
One range may contain multiple contiguous
functions and alignment bytes. The [build provenance audit](https://github.com/name1esshero/Marchen-Awakens-Romance/wiki/Build-verification)
checks their linked object providers and distinguishes them from preserved
assembly literals and original compressed data. A forced rebuild and deliberate
C/sprite/font source mutations verified that source changes reach the final ROM.

### A note on section padding

A function whose body is not a multiple of four bytes needs its alignment tail
declared in the same section. Left alone the assembler pads the tail with a
THUMB nop (`0xC046`) where the cartridge holds zeros. Contiguous functions
should share one section so the compiler's own `.align 2, 0` supplies the gap,
as `SetEntityRenderOverride` and `GetEntityRenderOverride` now do. Pinning
each function to its own section is an artifact of this project's layout, not
how the original was built.

### The filesystem

`src/nfp.c` and `include/nfp.h` decompile the accessors every asset load goes
through: `NfpGetArchiveBase`, `NfpGetDirectory`, `NfpGetData` and
`NfpGetEntryCount`, from `0x0807AAA0`, `0x0807AAD0`, `0x0807AAE0` and
`0x0807AB08`. The header fields they read at `+0x34`, `+0x38` and `+0x3C` are
exactly the count, directory and data offsets the extraction tools rely on, so
the C and the tooling agree on one documented structure.

Two details worth keeping: the IWRAM global at `0x03006114` points at
filesystem state whose first field is the mount array, so there are two
indirections before the index; and mounts are 24-byte records indexed by
handle, so the design supports several archives open at once even though this
cartridge ships one.

The glyph-index function, font glyph addressing, and engine character reading
now compile as matching C. Readable nonmatching C still documents NCD table
lookup outside the matching build. `src/nonmatching/archive.c` holds partial readings of the
background loader: `0x08027EAE` is inside `ArchiveTaskStep`, and its corrected
structures are in `include/archive.h`.

The analyzer's 19,634 candidate entries are not a reliable function count. The
refreshed pass seeds its graph with matching C and decoded native-command
handlers, while several historical labels are still inside routines. For
example `0x080032C4`, `0x080032CC`, `0x080032DC`, and
`0x080032F2` belong to the routine beginning at `0x080032B8`. Check control flow
before choosing a decompilation unit.

To replace assembly with C, add the source and alias, record the original ROM
address and occupied size in `src/decompiled.json`, regenerate the code split with `tools/split.py`'s `write_code` API, and run
`make compare`. Full extraction can reset edited asset sources; do not use it
as a routine C-only regeneration step.

## Filesystem coverage

Every NFP member now builds from a named source. `tools/named_maps.py` covers
the last two types that were still reaching the ROM as anonymous chunks, the
90 `TSC` tilemaps and 193 `KMP` maps, with extract, build and verify modes.

| Source of the ROM image | Bytes |
|---|---|
| Named assets | 14.43 MB |
| Remaining typed-but-undecoded binary inputs | 16,164 bytes |

A `TSC` member is not always a 2048-byte screenblock. The five decoded 8bpp resources use 256/1024-byte affine maps with one byte per tile. Regular background maps use 16-bit entries,
with the tile index in bits 0-9, horizontal and vertical flip at bits 10 and
11, and the palette bank in bits 12-15.

The remaining raw payloads are catalogued in
[`docs/raw-data-inventory.md`](raw-data-inventory.md). Renderer lookup
tables at `0x08F28410` and the consumable ID-zero sentinel now compile from C.
The bytecode VM's complete 256-entry opcode dispatch and its 19 named built-in
functions also compile as symbolic C tables.
The bundled libc's newlib `_reent` initialization and `_impure_ptr` now use their
real source structures as well. Long erased-flash spans use linker fills, leaving
three initialized opaque regions totalling 16,164 bytes: two UI/menu table
families and one dormant SDK debug-monitor image. The monitor's 3,952-byte
zero tail and the former 3,840-byte tail binary are now represented by exact
fill and repeated-pointer patterns. These high-ROM monitor regions are not the
game's event-flag storage; the retail cartridge header leaves the BIOS debug
path disabled.

## Checks and regeneration

```sh
python3 -m unittest discover -s tests -v
make graphics-audit
python3 tools/named_scripts.py audit
make -j4 compare
make clean
make -j4 compare
```

`make extract` re-extracts original assets from `baserom.gba` and regenerates the
split. Extraction can reset edited graphics; ordinary builds do not. Named
script extraction preserves existing records/comments and adds missing records.
Decoded assets no longer occupy tracked assembly. Graphics, maps, scripts,
still-undecoded raw data, and erased-ROM spans are placed by
`data/rom_data_sections.json`; PCM spans interleaved with code are placed by
`sound/sample_sections.json`. The build validates each generated payload's
length, creates disposable linker wrappers under `build/generated/`, and keeps
the same address-named sections. Japanese artwork replaced by `make english`
has its own manifest group, allowing the English linker to swap the complete
localized set as one object. Short zero alignment gaps compile as named C data
in `src/rom_padding.c`; large `0xFF` spans remain compact generated fills.

### Recovery snapshots

`make snapshot` creates a verified archive under `backups/clean-<UTC time>/`.
It includes editable graphics, palettes, animation tables, translations, C,
assembly, raw data, analysis, tools, the bundled agbcc compiler and the original
ROM. It excludes earlier backups, build output, caches and local agent/Git
configuration. Every archived file is checked against its SHA-256; file modes
and symbolic links are preserved. Errors stop snapshot creation.

Each backup includes `SHA256SUMS`, a per-file `manifest.json`, and `RESTORE.txt`.
Restore into an empty directory, then run `make -j4 compare` there. System
Python dependencies and the ARM binutils/preprocessor still need to be installed.
Snapshots do not automatically delete earlier recovery points.

The obsolete `assets_rle/` scan output is no longer a build input. See
[the graphics notes](../graphics/README.md#retired-rle-scan-output) for the retained
unclassified region and the limits of the former RLE identification.

## Audio and translation audit

[115 editable driver-referenced WAV samples](../sound/README.md) replace the old
statistical sound guesses. Audio now rebuilds from WAV and header JSON, including
computed loop interpolation guards. The driver-side MusicPlayer2000 sequencer,
mixing helpers, fades, and PSG channel updater are recovered in C. Editable song
sequence authoring and several game-side task constructors remain unfinished.
The decoded structures, execution path, and remaining boundary are documented
in [docs/sound-engine.md](sound-engine.md).

[Translation and English layout notes](../text/translation/README.md) explain the
actual dialogue printer, its double-byte English font mapping, and strict row
limits. The optional `make english` build hooks the recovered dialogue constructor
and the direct item name and description accessors used by menus. The ARM deck's
fixed-width category, element, equipment, and stat labels are decoded in
`src/menu_text.c`; its English labels stay within the original pointer-addressed
slots. Table descriptions are also mapped after the runtime `T0000 C0F04`
printer prefix; longer translations wrap into A-button pages. Emulator validation
and complete script/text discovery are still unfinished. Run `python3 tools/audit_setup.py`
for reproducible archive ownership and audio source checks.

### Generated compression files and cleanup

`make english` builds `mar_english.gba`; `make compare` verifies `mar.gba`.

English UI artwork uses sibling `*_en.png` sources in `graphics/ui/frames`
or `graphics/ui/cells`. Only `make english` selects them, compiling a separate
SYSTEM container under `build/english/graphics`; Japanese PNGs and palettes
remain the matching sources. All 206 user-reported UI frames now have English
artwork, including the material panel and credits. Thirteen credit-name
romanizations are provisional and explicitly flagged in the
[credit mappings](../graphics/ui/credits_translation.json); their Japanese originals
are retained there for correction. This count covers the reported set, not every
text-bearing graphic in the ROM.
Preserve palette indices and dimensions when editing ordinary variants. Staff
credits use explicit [English OAM layouts](../graphics/ui/source/english/credits_layouts.json)
so full Latin names fit without Japanese surname-tile sharing or gaps. These
layouts reuse the original cell records and reserved tile pool; they affect only
the English build and still need an in-game credits review.
The New/Continue/run options preserve their shared foreground words and
background layers.
[UI translation inventory](../graphics/ui/english.json) tracks all 206 user-reported frames and name-reading review work.
[Artwork editing notes](../graphics/ui/english.md) explain transparency and review.
The English link audit independently rebuilds both containers and verifies the
linked English tile bytes and credit layouts, while requiring Japanese sources
to match the ROM. Credit metadata changes are limited to OAM positions/shapes,
tile pointers, and the derived cell-tile reference count; palettes stay unchanged.

`make clean` removes both ROM outputs and `build/`, including generated `.lz`,
`.4bpp`, `.8bpp`, objects and localization tables.

All 344 loose source `.lz` files have been removed: 240 duplicate script copies
and 104 graphics templates. Named SPC sources under `scripts/nfp` still own the
script bytecode and compressed framing; edit their text through `text/nfp`.
Graphics compression is fully generated: the VRAM-safe encoder reproduces all
104 original streams from PNG/layout sources, including its nearest-match tie
policy. No ROM, original LZ file, or compression recipe supplies output bytes.
Edited graphics must fit their original compressed allocation; shorter streams
receive zero fill within that allocation. The default unedited sources match
both the original streams and complete ROM byte for byte.

BA06 background correction: `BA06.TCG` contains the two `BA06_00/01` planes. The three flame planes `BA06_BG0/1/2` use `BA06_BG.TCG` and its own palette; their editable images are now `graphics/backgrounds/BA06_BG.TCG.png`, `.layer1.png`, and `.layer2.png`. Both resources retain identical compressed bytes. Numeric-only TSC suffix matching prevents the former cross-resource pairing.

English battle-effect artwork: frames 0386–0389 translate 封印中 as “Sealed”; frames 0402–0406 translate パラメータ as “Stats” while preserving the expanding banner. Editable `_en.png` overrides are linked only by `make english` through a separate EFFECT archive object. `python3 tools/effect_text.py` explicitly regenerates these labels from the extracted Latin font.

ROM-tail audit: `python3 tools/audit_rom_tails.py` records section endings and scans the complete post-NFP region in `reports/rom/tails.json`. Valid LZ token streams are candidates, not proven assets; most current hits belong to SPC scripts. The final raw section contains repeated words, and the previously flagged ARM-code block remains unclassified. MWA now has two mapped textbox-border images using the KMP-declared palette bank 15; its compressed bytes are unchanged.

ROM audit (2026-09-12): `python3 tools/audit_rom_coverage.py` checks linked coverage and Japanese ROM equality. The current map covers all 16 MiB with 1,239 nonoverlapping sections and no gaps. Fresh graphics checks reproduce all 104 compressed inputs and account for 19,394 PNGs, including English overrides and authoring backgrounds. These are provenance checks, not proof of complete semantic decoding; 11 named graphics layouts remain unresolved. See `reports/audit/README.md` for current results and historical limitations.

MAP07_A now has two editable 2704×1960 cave-map layers. Its 338×245 tile dimensions exceed the old extractor-only limit, but all tile references and KMP plane bounds are valid. Raw tiles, map planes, and compressed output round-trip exactly. Ten named layouts remain unresolved; the renderer adds viewport tile/palette offsets before writing screen entries, so out-of-resource tile references must not simply be replaced with blank tiles.

Normal field maps use one KCG/KCL tileset/palette pair shared by two KMP planes. `KmpLoadField` loads the graphics once and reuses them for the second plane; these are not separate primary and secondary tilesets. Lower-level scene loaders can choose VRAM destinations and tile/palette offsets. See `tools/map_editor/README.md` for the traced parameters and remaining special-scene questions.

Special-scene map tracing: the PW screen loads PW_BG01 at VRAM 06000000 and PW_BOX at 06004000, using separate viewports. The box uses palette offset 1 and scroll (-60, -20). Verified call parameters are recorded in `maps/runtime_scenes.json` and exposed by the map editor API. Out-of-resource tile references remain flagged until their full VRAM context is decoded.

Sprite-authoring foundation: SprInit at 08011ECC is now readable C with an exact 40-byte agbcc match. Its native argument forwarding is host-tested, and the full Japanese ROM still matches. Sprite/event insertion and new-map registration remain unfinished; current editing is limited to verified existing data and literal arguments.

The SprInit creation worker (08010B6C, 160 bytes) is now matching C as well. Its asynchronous preparation/wait/completion behavior is host-tested. The preceding preparation task and full event/control-flow authoring remain undecoded; new sprite insertion is not yet enabled.

Both deferred sprite-reset workers are now matching C (228 bytes combined). Tests verify busy-slot waits, auxiliary teardown, record clearing and the single/all-slot inactive-record difference. SprInit preparation clears coordinates, so new placement must happen after that reset; sprite/event insertion and map registration are still unfinished.

English startup/shop backgrounds: `make english` consumes
`graphics/backgrounds/{T_C01,T_TTL06,SM_BG12}.KCG_en.png`. The English-only
object rebuilds both compressed tiles and their KMP map entries, so translated
letters can use independent tiles. Japanese PNGs, palettes, and map sources
remain the inputs to the matching build. Generated artwork references live in
`graphics/backgrounds/source/english/`; edit the indexed `_en.png` files.
The builder rejects palette-bank crossings, images larger than one 16 KiB
character block, and compressed streams exceeding the existing ROM allocation.
Removing an override restores that background's Japanese tiles and map.

English PNGs are authored sources. `make clean`, `make tidy`, and
`graphics-clean` remove build outputs, not these files. Graphics cleanup refuses
to delete `_en.png` files or Japanese PNGs with English companions; frame
consolidation retains their paths so overrides remain connected. The explicit
UI authoring commands `ui_text.py --write --replace` and
`ui_layered_text.py --refresh-frames` can intentionally regenerate English art.

Object resource-group family at 0x08028118: `ObjectSetResourceGroupByName`, `ObjectSetResourceGroup`, and `ObjectCopyFieldsFromTemplate` are now matching C in src/object.c, extending the struct in include/object.h with four newly-identified fields (unk_04, unk_08, unk_0C, unk_10, unk_18). `ObjectSetResourceGroup` conditionally updates whichever of resource/group/offset a caller passes something other than -1 for, then always re-derives a cached element count (unk_18) from `SpriteResourceGetLevel1`. `ObjectCopyFieldsFromTemplate` bulk-overwrites the 64-byte object from a caller's template but preserves the manager-owned record pointer and stashes the template pointer itself at +0x04.

`ObjectFreeNcdResources` (0x080281E0, 108 bytes) and
`ObjectFreeAuxiliaryResources` (0x0802824C, 104 bytes) now match in
`src/object.c`. Both release the active object's records before freeing and
clearing the array. The multiple-record flag is 0x0200, the stride is 72 bytes,
and the NCD sprite lies eight bytes into each record. The loop treats the
record count as signed: zero and negative counts skip per-record cleanup but
still free the array.

The earlier reference C used an unsigned comparison and folded the heap root
into one literal. Separate linker symbols for the IWRAM base and the object
heap root offset preserve the original two-load address calculation. Both
agbcc snapshots produced matching code after these corrections; the normal
compiler remains in use. The obsolete reference file and 212 bytes of
assembly bodies were removed. Host tests cover inactive objects, null records,
single records, multiple records, and zero/negative counts.

libgcc runtime cluster around 0x08080BFC: identified as `__divsi3` (signed division, 148 bytes) followed immediately by the default `__div0` handler (a 2-byte `mov pc, lr` stub) at 0x08080C90, both verified byte-for-byte against the real objects in tools/agbcc/lib/libgcc.a's `_divsi3.o` and `_dvmd_tls.o` (ignoring only the `bl` operand to `__div0`, which is relocation-dependent and resolves correctly). `__modsi3` (0x08080C94), `__udivsi3` (0x08080DD4), and `__umodsi3` (0x08080E4C) were already aliased in asm/iwram_symbols.s but still referenced by their raw `sub_` addresses at every call site in src/resource_native.c, src/script_bytecode.c, src/script_native.c, src/script_resource_table.c, and across asm/code/*.s; both sets of call sites (division helpers and __div0, a new alias) now use the readable names. These are genuine assembly library routines, not decompiled C — no C source was written for them, consistent with them being hand-written libgcc code in the original toolchain too.

sub_08003AE4/sub_08003E94 (0x08003AE4-0x08004230, ~1,600 bytes combined): identified but not yet decompiled to C. This is a task-based interpolation system built on CreateTask/FinishTask (0x0807A77C/0x0807A7AC): sub_08003AE4 creates the task, storing per-axis start/end coordinate pointers, a frame count, and a mode (0-4) selected via a 5-way jump table; sub_08003E94 is the resulting task's per-frame step callback, decrementing the frame counter and, on each call, writing one interpolated coordinate through __divsi3 and (for modes 1-4) a squared/curve lookup table, matching one of five easing curves. This looks like the engine behind smooth multi-frame sprite movement (the map editor's scripted-event movement preview is a plausible caller). Not attempted as matching C yet: the five interpolation-mode bodies are large, near-duplicated, and dispatch through a jump table, which is exactly the class of construct (switch-generated jump tables) most likely to resist agbcc byte-matching without a dedicated session; recorded here so the next pass does not have to re-derive this from scratch.

[PARTLY SUPERSEDED -- the removals stand, but the old "confirmed still necessary" list does not; see later structural findings.] Register-forcing cleanup: audited every `register T x asm("rN")`/`TARGET_REGISTER` use across the matching build (53 functions outside the legitimate BIOS SWI wrappers in src/bios_calls.c) to check which were load-bearing versus leftover decompiling scaffolding. Removed them (verified with a full `make compare`, not just a section-size check, since several cases matched in size but differed by a handful of bytes in operand order) from: all of src/battle_task_create.c (7 functions, including the DEFINE_SEQUENTIAL_MODE_TASK macro shared by 5 of them), src/encounter_task.c's CreateEncounterSpriteTask (whose header comment claiming the hints were required was stale and has been removed), all of src/save.c except CreateSaveWriteTask, src/font.c's GetFontGlyph, src/sound_m4a.c's SoundTrackReadWavePointer, and src/script_effect_native.c's ScriptNativeFieldEffectStart. Several other hints failed only the shallow removal forms tested at that stage. Later lifetime reconstruction removed both `NfpFindEntryIndex` constraints by using its midpoint for the initial name terminator, so historical failure lists here are not evidence that any hint is inherently required. Also standardized src/nfp.c from raw `__attribute__((section(...)))` to the shared `AT()` macro, matching every other file. Regenerate the authoritative current backlog with `make pret-audit`.

[PARTLY SUPERSEDED -- the removals stand, but the "confirmed still genuinely necessary" lists do not; see the REGISTER-HINT CORRECTION at the end of this file.] Register-forcing cleanup, round two: continued the audit into script_resources.c, ncd_sprite.c, script_resource_table.c, and sprite_tile_allocator.c. Cleaned (hints removed, byte-exact verified): ScriptResourceResetArray, NcdResetResource, ScriptResourceSet (7 hints, the largest single clean removal so far), SpriteTileAllocatorInit, and SpriteTileAllocatorFreeTotal. Later structural work also cleaned `NcdQueueSprite` by preserving the raw flags and masked queue group as separate live values, and cleaned `NcdRuntimeSpriteReleaseAllocation` by using its typed `partCount` member directly; `ncd_sprite.c` now has no register-forcing or inline-assembly machinery. The old failed-removal list was only a record of shallow candidates and did not establish necessity. `SpriteTileAllocatorRelease` still differs in a three-instruction operand allocation after a broader clean-C search and remains pending. Also standardized ncd_sprite.c from raw `__attribute__((section(...)))` to `AT()`. Not attempted in that historical round, and expected to be the hardest remaining cases based on how every dense/loop-heavy candidate had gone: sprite_affine_slots.c (both functions combine register forcing with nested loops), sprite_transform.c's three SpriteVectorRotate* functions and SpriteProjectPoint/SpritePackAffinePosition/SpriteBuildAffineMatrix, and sprite_affine_matrix.c's three Write functions. Regenerate the authoritative current state with `make pret-audit` rather than treating this history as a backlog.

game_tables.c pret-standards cleanup: eliminated every raw hex pointer per docs/PRET_STANDARDS.md. Named constants replace magic numbers (FRIEND_ARM_NO_OWNERSHIP_BIT, BATTLE_PRESET_SIZE, bit-shift forms for gResourceSlotMasks, ARRAY_COUNT-style *_COUNT defines for every table). gScriptNativeCommands (128 entries) now uses designated initializers with named string constants (gScriptNativeName_*) and, for 124 of 128 handlers, their real already-decompiled C names (discovered that the stored handler addresses have the THUMB bit set, i.e. real_addr = stored-1, which is what let the cross-reference against decompiled.json succeed) -- the remaining 4 (BgSet, PmbDeckMake, DeckMake, ShuffleDeckCopy) and all of gBattleActionHandlers/gEngineStartupHandlers (267 combined unique addresses, none yet decompiled) use sub_ADDR placeholders. Rather than editing the fragile misdecoded-as-code asm region those names' bytes live in (attempted once, reverted: literal-pool cross-references from unrelated code elsewhere turned out to point into the exact byte ranges being renamed, so deleting them broke distant "ldr rX, =label" loads), sub_ADDR symbols are declared as plain `.set` absolute aliases in the new asm/game_table_handlers.s, the same technique asm/iwram_symbols.s already uses -- zero risk to existing disassembly since no bytes or labels are touched, only a new symbol table entry added. gTwoDigitResourceNames/gGeneratedEffectNames strings are named the same way, via #define aliases over their existing fixed addresses (gTwoDigitName00..47, gEffectNameEF_GEN01..13), rather than AT()-pinning new const char[] copies, because the two tables' bytes turned out to be interleaved with unrelated strings in the same ASCII pool and other code's literal pool loads reference addresses inside that pool too. Verified with make compare after every step; two earlier attempts (deleting the misdecoded asm region outright, and an arithmetic slip that put the array's own AT() at the wrong address) were caught by full byte comparison and reverted before landing the final version.

sound_tables.c pret-standards cleanup: applied the same treatment as game_tables.c to the sound engine's data tables. gSongTable (221 entries) now references gSongHeader_000..gSongHeader_220 (already-named structs in src/song_headers.c) via designated initializers instead of raw AT()-pinned addresses. gSoundPlayerTable (9 entries) references &gSoundPlayer0..8 and gSoundPlayer0Tracks..8Tracks, the latter newly aliased in asm/iwram_symbols.s (each player's IWRAM track-pool base, .set against the existing 0x0300xxxx addresses -- zero risk, same absolute-symbol technique as every other asm alias this session). gSoundExtendedCommandTable (12 entries) and all 443 combined gVoiceGroupMain/Secondary/Effects (SoundToneData) entries had their handler/wave fields discovered to store THUMB-bit-set addresses; subtracting 1 and cross-referencing decompiled.json found the extended-command handlers were all 11/11 already-decompiled real functions (CallRuntimeHandler, SoundTrackReadWavePointer, SoundTrackReadToneType/Attack/Decay/Sustain/Release/PseudoEchoVolume/Length/ToneLength/PanSweep), and 112 of the 118 distinct `wave` addresses across the voice groups matched real extracted PCM samples in sound/samples/manifest.json, now named gWave_ADDR by `sound/sample_sections.json`. The remaining 6 unmatched wave addresses are honestly named gCgbWaveform_ADDR placeholders (added to asm/game_table_handlers.s) rather than guessed. SoundToneData.wave is polymorphic -- for PSG entries (type 1) it holds a small integer (0-3), not an address -- so values were classified by magnitude (>= 0x08000000) before any renaming was attempted, and small values were left as plain integer literals. Verified with make compare after every table (song table, player table, extended command table, then each voice group individually per the requested 20-30-entries-at-a-time cadence).

THUMB-bit rule made general and tooled: docs/PRET_STANDARDS.md section 5 now documents four required safeguards before applying the rule (verify the real address falls in a code region with a real name, always cast to u32 before adding the bit rather than relying on raw `void *` arithmetic, watch for double-indirection pointer-to-pointer tables, and consult a new audit tool) rather than treating it as a one-off game_tables.c discovery. Wrote tools/audit_thumb_ptrs.py, which scans every src/*.c for raw 0x08XXXXXX literals, checks address-1 against decompiled.json, and reports per-file rename candidates. Running it across the whole matching source tree (independent of the game_tables.c/sound_tables.c work, which had already been done by manual inspection) found one more real hit outside either file: src/task_constructors.c passed three raw THUMB-bit-set callback addresses directly to CreateTask that were already-decompiled functions elsewhere (VramFillTask in script_tasks.c, ScriptSpriteResetTask/ScriptSpriteResetAllTask in script_sprite.c) -- these were renamed to `(void *)((u32)Name + 1)` with matching extern declarations added. Verified with make compare.

Register-forcing cleanup, register-order hypothesis retested: tried the "reverse allocation order" idea from docs/PRET_STANDARDS.md section 5a against sprite_affine_matrix.c's SpriteAffineWriteNormal (the three-function Write cluster's representative case) -- stripped every TARGET_REGISTER hint and MATCH_RW/MATCH_OUT/MATCH_IN3 fence, kept the same declaration order, wrote plain natural C. Result: `arm-none-eabi-ld: ROM image is not 16 MB: a fragment changed size` -- a real content mismatch, not just a declaration-order fixable case. This proves only that the hints were load-bearing for that tested reconstruction; it does not show that the original source required register constraints.

The cluster is now resolved under the PRET policy. `SpriteAffineWriteNormal`,
`SpriteAffineWriteMirrored`, and `SpriteAffineWriteAlternateAxis` remain exact
named assembly, and their well-defined typed reconstruction lives in
`src/nonmatching/sprite_affine_matrix.c`. `SpriteAffineOamMatrix` documents
that `pa`, `pb`, `pc`, and `pd` occupy offsets 6, 14, 22, and 30 in four
consecutive OAM records. The accessor at 0x0807CC04 is correspondingly named
`SpriteEngineGetAffineOamMatrix`, replacing the less informative buffer-entry
name. Both compiler snapshots emit 148/152/148 bytes from the clean former
per-routine shape versus 152/156/152 bytes in the ROM. Reusing the angle local
for the first reciprocal matches the sizes but not the saved-register
allocation, so that spelling was rejected. The former uninitialized dummy
operands and all register constraints were removed, bringing the mechanical
PRET audit to zero hard findings.

pret-standards cleanup, remaining audit scope closed out: applied the same raw-hex-elimination treatment to every file flagged in the earlier full-codebase audit. script_native.c named its two shared literal-pool strings (sText_Empty, sText_PercentD) via #define alias, since (as with game_tables.c) the addresses sit in a misdecoded-as-code ASCII region shared with unrelated code. item.c's two consumable-name-table bases were already correctly named; standardized its raw `__attribute__((section(...)))` uses to the shared AT() macro instead, matching every other file. kmp_loader.c was already correctly named (no change needed). map_field.c, map_native.c, and scene_native.c each named their one raw ".KMP"/".NCD" extension-string address (sText_KmpExtension x2, sText_NcdExtension), verified against the actual ROM bytes at each address before naming rather than guessed. script_resources.c's two builtin-function-table registrations were discovered, by inspecting the raw bytes, to be exact type-punned reuses of two already-known tables: 0x081ACB7C is a 24-entry {name, handler} table of core VM/engine commands (dummy/Pad/Wait/GetVar family/CrtFade family/Bgm-Se playback, verified entry-by-entry against ROM bytes) not yet reconstructed as a matching C array so aliased as gScriptEngineFunctions rather than retyped, and 0x081AFEA4 is literally gScriptNativeCommands from game_tables.c reinterpreted through ScriptResourceEntry's compatible layout, re-declared extern under its real name; its third raw address (0x081AC698, a 12-byte zero-filled fallback record) is now sScriptResourceDefaultValue. sound_m4a.c's one remaining raw address followed the established THUMB-bit pattern: subtracting 1 landed on an existing sub_080783DC label already present in asm/code/code_0780C0.s, confirming it as a genuine not-yet-decompiled function rather than data, so it is now `(void *)((u32)sub_080783DC + 1)` with a matching extern declaration. Also fixed the sound_idle_wait.c/sound_tasks.c bonus-scope item flagged during the sound_tables.c work: all nine raw `(struct SoundPlayer *)0x03005F30`/`0x03005FB0` casts across both files now use `&gSoundPlayer0`/`&gSoundPlayer1`. tools/audit_thumb_ptrs.py now reports 0 remaining candidates across all of src/*.c. Verified with make compare after every file; full 140-test suite and audit_provenance.py (1588 compiled C / 1598 total mapped ranges, unchanged) both re-run clean at the end of this pass. Also retested (not just re-affirmed by pattern) the hardest remaining register-forcing cluster -- see the "register-order hypothesis retested" entry above -- confirming sprite_affine_matrix.c's fence-backed Write functions are genuinely necessary, not declaration-order artifacts. [SUPERSEDED: this held only for removing a function's hints all at once. Tested one hint at a time, sprite_affine_matrix.c gave up 24 of them byte-exact; see the REGISTER-HINT CORRECTION at the end of this file.]

ScriptNativeBackgroundSet decompiled to matching C (0x08012264, 148 bytes, the "BgSet" native command in gScriptNativeCommands): previously existed only as a read-only C sketch wrapped in `#ifdef NONMATCHING` inside src/map_native.c -- a preprocessor guard that is never actually defined anywhere in the build, meaning that C was pure documentation and the real ROM bytes were still linked from the untouched raw disassembly in asm/code/code_0100C0.s. Unwrapping it and testing surfaced two real gaps rather than the sketch being correct as written: the switch statement's `case 1:` (which does the same thing as `default:`) gets merged away by agbcc's switch lowering, so the compiled comparison chain pivots on value 2 instead of matching the ROM's literal, doubly-redundant `cmp r0,#1` / `cmp r0,#1` sequence -- fixed by rewriting the switch as an explicit if/goto chain that names each case's comparison directly, which does not get merged. Second, agbcc hoists each case's `ldr r5, =address` load above its branch when the assignment lives in the same compound `if (...) { assign; goto } ` block (a pure load has no ordering dependency the compiler is obligated to respect), while the ROM only loads the address after the branch is taken -- fixed by giving each case its own separate goto-labeled block instead of an inline compound statement, which stops the compiler from being able to hoist across the branch. Both fixes are examples of the section 5a "reverse register order" and "ldr/lsls scheduling" quirks applying to control flow shaping as well as register allocation -- restructuring equivalent C into a form closer to the compiler's actual lowering, not adding compiler hacks. Once byte-exact, the corresponding raw asm block in asm/code/code_0100C0.s was deleted (replaced with the standard "is decompiled as X(); see src/decompiled.json" marker matching every neighboring already-matched function) and src/decompiled.json gained its entry; game_tables.c's gScriptNativeCommands[42] handler reference was updated from the sub_08012264 placeholder to the real name. audit_provenance.py now reports 1589 compiled C / 1599 total mapped ranges (+1 from the prior 1588/1598), and the THUMB-bit audit tool (tools/audit_thumb_ptrs.py) also gained one fewer real unknown handler in gScriptNativeCommands (3 of the original 4 unknowns remain at the time of this entry: PmbDeckMake/DeckMake/ShuffleDeckCopy, all large multi-way jump-table dispatchers in the same family, not yet attempted -- flagged in an automated small-function sweep as still unresolved and likely to hit the same jump-table-resists-matching class documented for the sub_08003AE4 interpolation cluster. **Stale as of 2026-09-20**: all three have since matched as `ScriptNativePmbDeckMake`, `ScriptNativeDeckMake`, and `ScriptNativeShuffleDeckCopy` in `src/mapping.c`; see `src/decompiled.json`.).

Technique note -- fixing the ldr-hoisting mismatch (worked example: ScriptNativeBackgroundSet, 0x08012264): when a case assigns a pool constant and then jumps to shared code, e.g. `if (x == N) { ptr = ADDRESS; goto shared; }`, agbcc treats the load as unconditional and safe to hoist above the comparison, since the load itself has no side effects it must order after the branch. The ROM only performs the load once the branch is actually taken. Fix: give the assignment its own goto-labeled block instead of a compound if-body --
    if (x == N) goto caseN;
    ...
caseN:
    ptr = ADDRESS;
    goto shared;
-- which removes the load from being reachable in the same basic block as the comparison, so the compiler can no longer hoist it across the branch. Confirmed by objdump: the compound-if form put `ldr r5, [pc, N]` immediately after each `cmp`/before the `beq`; the goto-labeled form moved it to the branch target, byte-matching the ROM. Try this before reaching for `nonmatching` whenever a mismatch is confined to a load appearing one branch too early.

ScriptNativeShuffleDeckCopy decompiled to matching C (0x080128C8, 132 bytes, the "ShuffleDeckCopy" native command in gScriptNativeCommands): the raw asm in asm/code/code_0100C0.s recursive-descent-disassembled this function's own 22-entry jump table as if it were code, producing a spurious `sub_0801290C` label and a long run of nonsense `cmp r1,#70`/`lsrs r1,r0,#32` instruction pairs -- the same "ASCII/data misdecoded as code" failure mode already documented for game_tables.c's string pool, but here hitting a jump table instead of strings. Extracting the raw ROM bytes directly (bypassing objdump's instruction-level view entirely) and parsing them as a flat array of 22 little-endian words resolved it: the table's true base is one word after its label (`ldr r1,_080128E0` loads a pooled constant that itself holds the address 0x080128E4, not 0x080128E0 -- an easy trap when skimming disassembly, since the pool word and the table's first real entry sit at consecutive addresses and both look identical). Once correctly parsed, the table has exactly two distinct targets: a shared handler that forwards args[0..2] to sub_080087EC (not yet decompiled), taken for original deck-type values {1,3,4,6,7,8,9,22}, and a no-op default for every other value in 1..22. This compiled to a plain `switch` with case-fallthrough (matching the existing ScriptNativeSelectLayer style already in src/mapping.c) and matched byte-for-byte on the first attempt -- no register hints, no restructuring, no ldr-hoisting workaround needed here, unlike ScriptNativeBackgroundSet. Verified with make compare; audit_provenance.py now reports 1590 compiled C / 1600 total mapped ranges (+1). Two siblings in the same jump-table family remain undecompiled and are the next candidates: DeckMake (sub_080127F8, 22-way) and PmbDeckMake (sub_080129F4, 22-way) -- both immediately adjacent to this function in ROM and very likely to have the same base-address-off-by-one trap in their raw asm, so extract their table bytes directly rather than trusting the .s file's own labels when attempting them.

[SUPERSEDED: the function still matches, but the register pin described here
has been removed; see the correction below.] ScriptNativeDeckMake decompiled
to matching C (0x080127F8, 208 bytes, the "DeckMake" native command in
gScriptNativeCommands, immediately adjacent to ShuffleDeckCopy): same
jump-table-base-off-by-one trap as ShuffleDeckCopy (the `ldr r1,_08012814`
pool word holds 0x08012818, one word past the label, and the true table starts
there), and the same case set {1,3,4,6,7,8,9,22} forwarding to a shared
handler. The body copies a 20-entry s16 table from args[1..20] into offset+14
of whatever sub_08055F4C(mode) returns, then flags one bit per raw VM argument
in the game-state deck bitset via BitSet. The first reconstruction used a
forced `r3` mode local to exchange the mode and copy-loop counter registers;
that conclusion was incomplete.

CORRECTION -- ScriptNativeDeckMake clean-C register allocation: the ROM resets
`r4` after the copy and reuses it as the ownership loop index. Modeling both
loops with the same signed `i` local extends that real variable's lifetime and
naturally assigns it to `r4`, leaving the cached mode in `r3`. Casting `i` to
`u32` only for the second comparison preserves its unsigned branch against the
`u32 count` parameter while the first loop retains agbcc's signed countdown.
This source matches every byte without a register request, compiler barrier,
volatile access, or build change. See `docs/COMPILER_HINT_CLEANUP.md` for the
reusable pattern.

ScriptNativePmbDeckMake decompiled to matching C (0x080129F4, 224 bytes): decoding the ROM bytes as forced Thumb first established that the apparent instructions at 0x08012A10..0x08012A64 are the function's 22-entry jump table, and that modes {1,3,4,6,7,8,9,22} share the real body. The body clears twenty halfwords at record offsets +14 through +52, accepts only entries whose `CountPmbDeckEntryCopies()` result is at most 98, packs accepted values at the front, and marks their ownership bits. An explicit `s16 zero = 0` gives the clear value and array base the ROM's r2/r1 allocation, while retaining `&gMapGenerationRoot` as a local places the global-slot address in r7 at the correct point. The final pointer mismatch was resolved by recovering the likely source abstraction: use an integer `outputIndex` for the packed destination and keep `args[i + 1]` as an indexed input. agbcc then performs two independent loop-strength reductions, naturally producing the ROM's r5 input cursor and conditionally advanced r4 output cursor. This clean form has no forced register, volatile access, dead branch, or compiler workaround. The raw assembly block and nonmatching source were removed, the native-command table now names the function, and the complete ROM remains byte-identical.

ScriptRunFrameStep nonmatching diagnosis corrected (0x08080070): the ROM does not reload `gScriptContext` for the callback lookup as previously documented. At the start of each callback-bit iteration it loads the context into r4, reaches the frame through `context->state->frame`, clears the selected flag, and then reloads `state->frame` through the same context before reading `callbackAddresses[bit]`. Modeling those accesses with the VM's recovered shared-storage union is the missing alias information: it now reproduces the r4 context lifetime, the post-store frame reload, the exact frame+0xAA flag address, r6 global-slot lifetime, and r5 loop index. The remaining mismatch is one low-register cluster: the ROM holds mask/value in r1/r3 and copies the value to r0 for BIC, while agbcc holds them in r3/r1 and clears r1 in place. The old CSE diagnosis was false and has been removed.

CreateEncounterResetTask promoted to matching C (0x0806EFCC, 76 bytes): the
four-iteration loop's apparent 16.16 fixed-point induction is agbcc's
strength reduction of `i = (s16)(i + 1)` on an `s32` loop variable. That
explicit assignment narrowing produces the ROM's initial zero argument,
`0x10000` next-value accumulator, arithmetic high-halfword extraction, and
signed `<= 3` comparison exactly. Declaring the variable itself as `s16`
instead emits repeated low-halfword extension and does not match; a plain
`i++` emits a normal integer loop. The raw assembly was removed, the native
caller now uses the descriptive name through `task_constructors.h`, and the
linked ROM remains byte-identical. This is clean type-driven C with no forced
register, inline assembly, volatile qualifier, or compiler change.

ScriptRunFrameStep lifetime refinement (still nonmatching): one union pointer
scratch used first for the current VM context and later for the opcode-handler
table naturally assigns the context to the ROM's r4. Reusing one `u32` value
for the callback bit mask and then the callback address assigns it to r1 and
moves the loaded flag word to r3. Writing the test in its recovered operand
order, `value & flagWord`, also reproduces the ROM's `mov r0, r1; and r0, r3`
sequence. The candidate now differs only in the clear:
agbcc emits `bic r3, r3, r1; strh r3, [r2]`, while the ROM copies r3 to r0,
clears r0, and stores r0. Named result, copied-record, scalar-width, compound
assignment, operand-order, shared-result, inline-helper, and declaration-order
forms were tested; none retained that final copy without adding false source
semantics. The function remains in `src/nonmatching/` as PRET standards
require.

[PARTLY SUPERSEDED -- 0x080569B0 is now matching C; see the correction below.] Hidden-code audit (code misdecoded as data, the inverse of the game_tables.c/jump-table traps documented above): scanned every asm/code/*.s file for runs of 8+ consecutive raw `.4byte`/`.byte` directives (i.e. regions the original recursive-descent disassembly gave up on and emitted as inert data) whose bytes begin with a Thumb `push {..., lr}` prologue encoding. 43 such runs found across the codebase, several showing the unmistakable `mov r7,r10 / mov r6,r9 / mov r5,r8 / push {r4-r7,lr}` idiom Thumb code uses to save high registers -- a strong signal of genuine compiled prologues rather than coincidental data bytes. One was independently confirmed two ways at once: sub_080569B0 (the address PmbDeckMake's investigation above needed a `.set` alias for, since no label existed there) is exactly the first candidate this scan flagged in code_0500C0.s, sitting immediately after the already-labeled sub_08056984's real `bx r1` epilogue -- the original disassembly's reachability walk simply never found an internal branch into it, since (as far as could be told before this session) nothing else in the already-decoded portions of the ROM calls it. Disassembling its 72 bytes gives a fully coherent, self-consistent function (an 8-iteration accumulation loop over a lookup table at a literal-pool address, clamped to a max of 98 -- exactly matching how PmbDeckMake's nonmatching reference uses its return value). Attempted to give it a proper `.global`/instruction-level label in place of the `.4byte` run (converting data directives to their equivalent mnemonics is normally byte-identical and should carry zero risk) but this broke alignment across thousands of downstream lines in the same file -- GNU `as`'s own encoding choices for `bl` and `ldr rX, =literal` do not always reproduce the exact original bytes even when the semantic instruction is identical, so a hand-transcribed disassembly is not a safe drop-in replacement for the original bytes the way it would be in, say, LLVM's disassemble/reassemble round trip. Reverted immediately (`make compare` confirmed byte-exact again) and kept the existing `.set` absolute-alias technique instead, which touches zero bytes and was already in place for this address. The other 42 candidates are unverified leads, not confirmed hits -- each needs the same two-step check this one got (cross-reference for an actual caller, then disassemble and sanity-check control flow) before being trusted. Their addresses, by file:
code_0000C0.s: 0x08002158 (now `IsMainMountName`), 0x080028EC, 0x08003438, 0x0800382C, 0x080041E0, 0x08004E88, 0x080073DC
code_0080C0.s: 0x08009868, 0x0800A3B8, 0x0800A484, 0x0800A550, 0x0800DCF8
code_0100C0.s: 0x0801674C, 0x08017A74
code_0180C0.s: 0x08019818, 0x08019C08
code_0200C0.s: 0x08027BEC
code_0280C0.s: 0x0802AB44, 0x0802AD98
code_0400C0.s: 0x08042260
code_0500C0.s: 0x08051BD4, 0x08053ADC, 0x080544CC, 0x08056578, 0x0805685C, 0x080571E8
code_0580C0.s: 0x0805DBF0
code_0600C0.s: 0x08065E88 (now `CreateFieldEventModeTask`)
code_0680C0.s: 0x08068F4C, 0x0806B98C, 0x0806C758 (now `RuntimeAreFirstFlagsSet`), 0x0806D60C, 0x0806DEC0
code_0700C0.s: 0x08075ED4, 0x08077370, 0x08077B44
code_0780C0.s: 0x0807D260, 0x0807EA90, 0x0807F1B8, 0x0807F3DC
code_0800C0.s: 0x08081554, 0x08082390
If pursuing these, alias with `.set` (never hand-splice instructions into the byte stream) and verify each with the same cross-reference-then-disassemble check before writing any C against it.

Correction for 0x080569B0: it is now the byte-exact
`CountPmbDeckEntryCopies` in `src/game_state_records.c`. The function starts
with the saved count for one PMB entry, adds its occurrence count across all
eight signed `gBattlePartyDefaults` deck IDs, and maps totals above 98 to the
sentinel 99. Its 16.16 induction counter is genuine source behavior; spelling
the fixed-point counter, copied pre-increment value, and advancing table
pointer directly reproduces all 72 bytes. The raw `.4byte` block and temporary
`.set` alias have been removed. This confirms that suspected data runs should
be reconstructed from their behavior rather than transcribed to assembly.
Bulk small-function decompilation, round one: RuntimeGetPointerE3C (0x08009508, 24 bytes, `u8 *gSecondaryRuntime` indexed pointer-array getter at fixed offset 0xE3C) decompiled to byte-exact matching C, following the same file's existing RuntimeGetPointerE30 precedent exactly. This required discovering and documenting a new technique: unlike every previously-decompiled function this session, this one was NOT in its own dedicated `.section .rom.ADDR, "ax"` block -- it was one of many small functions packed inline inside a single large shared section (`.rom.0000931C`, ~1KB, covering a dozen-plus unrelated functions with no internal section boundaries). Simply removing its raw asm and adding an AT()-pinned C replacement silently corrupted the ROM layout: since linker sections are concatenated by name-sort order with zero gaps, shrinking the shared section just closed the hole instead of leaving room for a same-named replacement section, shifting everything physically after it forward and breaking call sites throughout the ROM (caught only via `arm-none-eabi-nm` showing the new function at the wrong address, since `make` itself did not error). The fix: insert a new `.section .rom.<next-function-address>, "ax"` + `.syntax unified` directive immediately before whatever function originally followed in the shared section, splitting it into a correctly-shortened head and a newly-and-correctly-named tail. Zero byte risk, confirmed via `make compare`. Documented and relayed to the parallel decompilation agents working other files, since this pattern (functions living inside shared multi-function sections rather than their own dedicated ones) is common outside the handful of larger, individually-`tools/split.py`-sectioned functions handled earlier this session.

[SUPERSEDED -- see the CORRECTION a few entries below, and docs/AGBCC_CODEGEN.md: the ldrsb/ldrb reasoning in this entry is wrong.] Three adjacent candidates in the same cluster (sub_0800943C/GetField234, sub_0800945C/SetField234, sub_08009498/SetField34C -- all `gSecondaryRuntime`-indexed byte field accessors at offsets 0x234/0x34C) were attempted and reverted after failing to reproduce exact register allocation despite several C restructuring attempts (variable declaration order, expression shape, and a register hint that fixed the store's final base register but left operand order and an unrelated pool-load register choice still mismatched). The getter's mismatch looks like a genuinely different codegen path (`ldrb`+shift-sign-extend in the ROM vs `ldrsb` in every C shape tried, mirroring the documented "different agbcc pass per ROM region" possibility already noted for sound_m4a.c) rather than something a C-level rewrite can fix without forbidden techniques (forced registers used speculatively without proof, compiler flags). Reverted cleanly (confirmed via `make compare`) rather than force a fakematch or leave a broken intermediate state. `RuntimeGetPointerE3C` is the only net addition from this cluster; audit_provenance.py now reports 1592 compiled C / 1602 total mapped ranges (+1).

Bulk small-function decompilation, round two: IwramSetField3FD5 (0x08001A34, 20 bytes), IwramGetPointer2860 and IwramSetPointer2860 (0x08001B34/0x08001B4C, 24 bytes each) decompiled to byte-exact matching C, all three using the already-declared-but-previously-unused gIwramField3FD5Offset/gIwramPointer2860Offset symbols in runtime_accessors.c (evidence those names were anticipated but never actually wired up before this session). Two more instances of the shared-section extraction technique from the previous entry, including one case (IwramSetPointer2860) sitting directly before a large, clearly-hidden-code-bearing data tail (multiple `push {r4-r7,lr}`-prefixed words immediately follow its own pool constant) -- left untouched and flagged for a future hidden-code investigation pass rather than pursued now.

Technique note -- forcing a parameter into a specific register without an extra copy instruction: `register T x asm("rN") = param;` used directly as a fresh local (not renaming the parameter itself -- attempting `func(register u32 x asm("r0"))` in the parameter list is a syntax error in agbcc) reliably pins that value to the named register for the rest of the function, and because it's initialized directly from the incoming parameter (already in that register per AAPCS for the first few arguments), agbcc does not emit a redundant move. This differs from hinting a *derived* value (e.g. `register u32 addr asm("r0"); addr = base + offset;` computed mid-function) -- that consistently added an extra instruction to relocate whatever was already sitting in r0 out of the way first. The fix for IwramGetPointer2860/IwramSetPointer2860's register-order mismatch (compiler kept the running pointer total in r1, ROM has it in r0) was renaming the incoming parameter to `index0` and introducing `register u32 index asm("r0") = index0;` as the very next line, then writing the rest of the function in terms of `index` -- zero extra instructions, and the resulting instruction order matched the ROM exactly on the first attempt once the hint was placed correctly. Also confirmed empirically (not just by the existing ObjectFreeNcdResources documentation) that `(u32)externSymbolA + (u32)externSymbolB` between two different extern symbols is NOT constant-folded by agbcc into one literal -- unlike two raw hex address literals, which are -- so combining two named offset/base symbols in one expression is safe and still produces two separate pool loads, useful for matching ROM code that computes a combined base+fixed-offset before adding a variable index.

Bulk small-function decompilation, round three: GameStateGetBuffer3F38 (0x08005360, 24 bytes, `GAME_ROOT`-style pointer getter -- root's game-state base plus a fixed 0x3F38 offset) decompiled to byte-exact matching C. Reused the already-declared `gMapGenerationRootOffset` symbol (0x3FDC) and `gIwramBase`, matching this file's existing `GAME_STATE_BASE` macro pattern exactly instead of writing a raw `0x03003FDC` literal -- confirmed empirically that the raw-literal form (which worked fine for ScriptNativeDeckMake's `GAME_ROOT`-equivalent access earlier this session) does NOT reproduce this particular function's bytes, because the ROM computes the field offset (0x3F38) by reusing the *already-loaded* 0x3FDC pool register and subtracting 164 from it in place, rather than loading a third, separate 0x3F38 pool constant -- writing `0x3F38` directly in C, even split across two extern symbols added together, produces an extra unwanted pool load since the compiler has no reason to know it should reuse gMapGenerationRootOffset's value arithmetically instead of just loading the destination constant fresh. Expressing the offset explicitly as `(u32)gMapGenerationRootOffset - 164` (matching the ROM's own derivation) and placing that subtraction after the pointer dereference (matching the ROM's exact instruction order) fixed it in two iterations. This confirms, again, that agbcc reliably picks the cheapest-looking encoding for a given C shape rather than the ROM's actual original derivation, so getting a byte-exact match sometimes requires reverse-deriving the ROM's specific arithmetic path (not just its final numeric result) and writing C that walks the same path. audit_provenance.py now reports 1596 compiled C / 1606 total mapped ranges after this session's four-function bulk-decompilation pass (RuntimeGetPointerE3C, IwramSetField3FD5, IwramGetPointer2860, IwramSetPointer2860, GameStateGetBuffer3F38 -- five, not four; corrected count).

[PARTLY SUPERSEDED -- the matches in this entry stand, but its conclusion about *why* the 0x234 getter differed is wrong; see the CORRECTION below.] Bulk small-function decompilation, round four: RuntimeActorGetField358 (0x0800975C, 28 bytes, s16), RuntimeActorGetField79C and RuntimeActorSetField79C (0x08009794/0x080097B4, 32/28 bytes, s8) decompiled to byte-exact matching C on the first attempt each, using the ACTOR_LATE_GET_S16/ACTOR_LATE_GET_S8/ACTOR_LATE_SET_S8 macros already sitting unused in runtime_buffers.c. Unlike the earlier-reverted 0x234 field accessor pair, these three ROM functions already used direct `ldrsh`/`ldrsb` register-offset loads (not the older `ldrb`+shift-sign-extend idiom), so the plain `return *(s16 *)base;`/`return *(s8 *)base;` macro body matched agbcc's natural codegen without needing any register hints -- confirms the earlier hypothesis that the 0x234 getter's mismatch was a genuine different-codegen-path issue specific to that function (or its ROM region), not a flaw in the LATE macros or the general approach. Another adjacent hidden-code-bearing data tail was found and left untouched (7 words between RuntimeActorGetField358's own pool constant and RuntimeActorGetField79C, added to the same future-investigation list as the earlier one in this cluster). audit_provenance.py now reports 1599 compiled C / 1609 total mapped ranges.

CORRECTION (later, after reading the agbcc source): the diagnosis in the two entries above is wrong, and no part of this ROM was built by a different compiler pass. `ldrsb` and `ldrb`+`lsl #24`+`asr #24` are both emitted by the single `*extendqisi2_insn` pattern in gcc/thumb.md, and which one appears depends only on whether the destination register is also the base register: when they coincide the compiler cannot use `ldrsb` non-destructively and falls back to the shifts. That is a register-allocation outcome, reachable from ordinary C by controlling how long the base pointer stays live -- not evidence of a different codegen path. The sound_m4a.c premise those entries lean on is itself real but narrower than they assume: the Makefile really does build sound_m4a.c and sound_cgb_update.c with old_agbcc, and only those two files. There is no evidence of the compiler varying by ROM region, and that idea should not be used to explain away a mismatch elsewhere. The 0x234 cluster is therefore worth another attempt on those grounds. See docs/AGBCC_CODEGEN.md for the pattern table and the probes that confirm it.

Stale-duplicate cleanup: found and removed two dead `#ifdef NONMATCHING` stubs whose addresses had since been superseded by real, currently-matching implementations elsewhere -- both were never compiled (the project never defines NONMATCHING for the default build; see the Makefile's `ifdef NONMATCHING` guard around `src/nonmatching/*.c`), just stale leftovers from earlier abandoned decompilation attempts. `RuntimeGetPointerTableEntry` (src/table_accessors.c, AT("00009508")) duplicated this session's own newly-matched `RuntimeGetPointerE3C` (src/runtime_buffers.c) at the exact same address. `ScriptNativeConfigureActorSlots` (src/script_native_adapters.c, AT("00012C68")) duplicated the already-matching `ScriptNativeSetBattleParty` (src/mapping.c) -- identical logic, just a different name from an earlier pass. Removed both (plus their now-unused `extern` declarations) rather than leaving misleading dead code that could confuse a future pass into thinking those addresses were still open. A full scan of every `#ifdef NONMATCHING` block across the codebase against src/decompiled.json found no further duplicates. Verified with make compare (no behavior change, since neither stub ever compiled).

Bulk small-function pass, batch B (asm/code/code_0180C0.s, code_0200C0.s, code_0280C0.s, code_0400C0.s, code_0500C0.s, code_0580C0.s, code_0600C0.s): 33 functions decompiled and verified byte-exact (`make compare` clean after every group), 1,144 bytes of asm removed from those files. Method: enumerate `.thumb_func` blocks whose label address is not yet in src/decompiled.json, disassemble the real bytes out of baserom.gba rather than trusting the .s text (the splitter emits `bl` to unlabelled targets as raw `.2byte`/`.4byte`, which hides the instruction stream), cut the function's bytes out of the .s only after a byte-size walk over the removed lines lands exactly on the next function's address, replace them with the `@ AAAAAA..BBBBBB is decompiled as Name(); see src/decompiled.json` marker plus a `.section .rom.00BBBBBB, "ax"` split so the following code keeps its own address (the shared-section trap: removing bytes from the middle of one big section otherwise slides everything after it), and rename every `bl sub_ADDRESS` reference in asm/ and src/ to the new C name. Iterating on codegen is much faster against a single .o than a full ROM build: cpp + agbcc + as on one throwaway .c and `objdump -d` the result, then compare instruction-by-instruction with the ROM disassembly; a full `make && make compare` only as the group-level confirmation. Functions: item.c gained ItemGetField78 (056F68) and ItemGetField7C (056F7C); runtime_buffers.c gained RuntimeActorGetByteA4 (019C64) and RuntimeActorGetByte66 (019CA0); runtime_accessors.c gained GameStateGetEntry2768/2AE0/31D0 (0568B4, 056EE0, 057138), GameStateGetEncounterValue (0577E4) and GameStateGetEncounterMode (057844) -- both named from their only callers, ScriptNativeGetEncounterValue/Mode in resource_native.c -- plus GameStateSetFlag2730 (056A34), GameStateTestFlag2730 (056A60), GameStateTestFlag26F8 (056B2C), GameStateGetCurrentEntry3894 (056130) and GameStateClearEntry31D0 (057174); runtime_misc.c gained GameStateClearRecord426A (057514) and InputRepeatRearm (02AE74); new src/game_state_records.c holds the 84-byte record family at state+0x35E0 (GameStateRecordSetField4 055FE8, GameStateRecordSetField6 05601C, GameStateRecordAddField6 056050), the s16 table at +0x3894 (GameStateSetEntry3894 0560C4, GameStateGetEntry3894 0560F8), GameStateCopyRecord (056CD0), GameStateGetEntry2768Total (056984) and GameStateGetPartField64C (056DFC); new src/object_group.c holds ObjectGroupReset (029E00) and ObjectGroupSetFlag2 (029E34); new src/scene_draw_adapters.c holds SceneDraw5F874 (05F874); map_field.c gained InitializeFieldDisplay5A4 (0558A4), a third sibling of InitializeMapFieldDisplay. Five agbcc idioms did nearly all the work and are worth reusing: (1) a 16-bit parameter that the prologue sign-extends *in place* (`lsls r0,r0,#16 / asrs r0,r0,#16` with no preceding `adds rN,r0,#0`) means the parameter was declared `s16`, not `s32` cast at the top of the body -- declaring it `s16` and copying it into an `s32` local is what reproduces GameStateGetPartField64C exactly; (2) conversely, a preamble that copies an argument to a callee-saved register and only then shifts it is `v=value; v=(s16)v;` as two statements, and writing `value=(s16)value` instead costs one extra `adds`; (3) the map-generation root is reached as `iwram=gIwramBase; offset=(u32)gMapGenerationRootOffset; base=*(u8 **)(iwram+offset);` with those two locals spelled out in that order -- the expression form in the GAME_STATE_BASE macro allocates the two literals into the opposite registers, and when the same function later uses the offset again (`offset-=180`) the local form is the only way to get the `subs r1,#180` literal reuse the ROM has; (4) walking a base pointer one statement at a time (`base+=0x3894; base+=index;`) reproduces the ROM's add order, while a single compound expression reorders the adds and, worse, lets agbcc fold a nearby constant (it derived 0x64C as `subs r1,#60` off a live 1672 instead of loading the 0x64C literal the ROM uses); (5) storing a constant that the ROM loads straight into the store register (`ldr r0,=999 / strh r0`) needs the constant assigned to a local first (`stored=999; field=stored;`), since assigning the literal directly costs an extra `adds r0,r2,#0`. Trailing 0x0000 alignment padding is supplied by the established `AT("000XXXXX") const u8 NameTail[2]={0};` trick -- GNU as otherwise pads a code section with a 0x46C0 `nop` and the two bytes mismatch. One bonus hidden-code find: 0805601C is a real function (GameStateRecordSetField6) that the original recursive descent left as a `.4byte` run between two decoded neighbours; nothing in the ROM calls it (checked with a full-image BL scan), and its signature is taken from the byte-identical sibling at 08055FE8, which is the only reason it was safe to write C for it. Left mid-investigation, each blocked on register allocation rather than logic: 08055FB8 (record field-2 accumulator clamped against field 4 -- the logic is `v+=field2; field2=v; v=(s16)v; limit=field4; if (v>=(s16)field4) field2=limit;` and the only mismatch is that the ROM keeps the record pointer in r1 and the limit in r2 while agbcc emits r2/r1, unaffected by declaration order or by inlining the limit load); 08055F4C (the record lookup itself, `index=(s16)sub_08055EC8((s16)id); if (index==-1) return index; else return *(u8 **)(iwram+offset)+index*84+0x35E0;` written with a single `result` local so the early return lays out as `bne`/`b` like the ROM -- structurally identical output, index in r2 instead of r1 and the root pointer in r1 instead of r2); [PARTLY SUPERSEDED: 08055FB8 now matches clean C as GameStateRecordAddField2; the resolver at 08055F4C remains assembly because its clean candidate still swaps r1/r2.] 08056290 and 080562C8 (the 999,999-saturating counter at state+0x38BC: 08056290 needs the root pointer re-read after a *conditional* store, which the macro form does reproduce, but with r3/r4 swapped against the ROM; 080562C8 additionally needs the value re-loaded after an *unconditional* `+=`, and agbcc forwards the stored value instead, so some other source shape is involved); 0801B7FC and 0801DADC (identical CreateTask adapters, correct size, one register-allocation difference around the shared 0xFFE0 literal) and 0801DB8C (same family, needs the 0 hoisted above the 256); 080577C0 (the encounter-value setter paired with GameStateGetEncounterValue -- correct size, value lands in r2 instead of r1); 080577A0 (digit-to-character, where agbcc merges the two branches into `+48` then `+7` while the ROM keeps two separate `adds`); and 08056F68's sibling shape generally. Also examined from the earlier hidden-code candidate list: 0x0802AB44 is genuine code (a printf-family number formatter whose entry point the disassembler missed although its body from 0802AB7C onward is decoded, with four real callers at 0802AA6C/AA82/AA98/AAAE inside the format loop at 0802AA12), 0x0802AD98 is a genuine 46-byte Shift-JIS-aware character emitter called from 0802AACA (writes a two-byte character when the high byte is 0x81..0x9F, otherwise one byte, NUL-terminates and returns the length), 0x080571E8 is a genuine 512-byte CpuCopy between state+0x33D0 and state+0x31D0 called from 0806CC06 (the mirror of the already-decompiled GameStateCopyMapBuffer at 00057218), 0x0805DBF0 (caller 0805CD14) and 0x080544CC (caller 0806726A) are genuine but large; 0x08019818, 0x08027BEC, 0x08042260, 0x08051BD4, 0x08053ADC, 0x08056578, 0x0805685C have no caller anywhere in the image (full BL scan plus even-word and THUMB-bit pointer scans) and are deferred; 0x08065E88 has since been recovered as byte-exact `CreateFieldEventModeTask`; 0x08019C08 does have a caller at 08019AD6 and is a small five-argument initialiser, not yet written.

Bulk small-function pass over code_0680C0.s/code_0700C0.s/code_0780C0.s/code_0800C0.s (batch C), 12 functions / 584 bytes, all verified byte-exact with `make compare` after each one: SpriteRuntimeInit (0x080804BC, 48), SpriteRuntimeSetFields8C4 (0x08080504, 56), SpriteRuntimeSetFlag800 (0x08080574, 64) and SpriteRuntimeTestFlag800 (0x080805B4, 28) in the new src/sprite_runtime_6120.c; ScriptResourceSlotFirst (0x0807F32C, 40), ScriptResourceSlotSecond (0x0807F354, 44) and ScriptResourceSetStringValue (0x0807F3DC, 92) in src/script_resources.c; ScriptResourceSetRecord224 (0x0807F1B8, 32) in src/script_resource_handles.c; FindLowestSetBit (0x080705F0, 48) in the new src/bit_scan.c; BattleRuntimeSetArena (0x08070214, 36) in src/simple_adapters.c; MapGenerationRelease (0x08070140, 60) in src/mapping.c; RuntimeStoreCurrentRecord14C (0x0806C6F8, 36) in src/runtime_core.c. Several reusable lessons came out of it. (a) The `.set alias, CSymbol` trick for keeping a removed function's `sub_08XXXXXX` name resolvable does NOT work -- GNU `as` equates to a symbol that is undefined in that translation unit and exports nothing, so the link fails with "undefined reference"; the working approach is the one the project already uses for CpuFill/CpuCopy, i.e. renaming the `bl sub_08XXXXXX` call sites in asm/code/*.s to the new C name (a pure symbol-name edit, identical encoding, zero alignment risk). SpriteRuntimeSetFields8C4 alone had 79 such call sites across 12 files. (b) agbcc's *tail merging* is what produces a single shared store at the end of an if/else: writing SpriteRuntimeSetFlag800 with explicit `flags`/`value` locals and one trailing store (the "obvious" transcription of the ROM) reproduced the logic but permanently swapped r0/r1 in both arms; the plain, natural `if (enabled) *p |= 1<<bit; else *p &= ~(1<<bit);` matched on the first try because agbcc merges the two identical `str` tails itself. Prefer the natural spelling and let the optimizer do the merging. (c) Block *order* is the most common near-miss in these guard-style accessors. ScriptResourceSlotFirst/Second emit the failure block (`movs r0,#0; b`) between the guard and the success block; a plain `if (bad) return 0; ... return ptr;` emits them the other way round. `if (ok) { ...; if (ok2) goto found; } return 0; found: ...` reproduces the ROM order exactly, and the same trick (with an extra `goto` pair) was needed for FindLowestSetBit, where the ROM additionally uses `bne X / b Y` instead of an inverted `beq` -- a tell that the source reached the not-found return through its own explicit branch rather than by falling out of an `if`. (d) `pop {r0} / bx r0` versus `pop {r1} / bx r1` in a Thumb epilogue is a reliable **return-type** signal, not noise: agbcc pops into r0 only when r0 is dead, i.e. the function returns void. ScriptResourceSetRecord224 was written returning `s32` first and mismatched on exactly those two halfwords; changing it to `void` matched. (e) The `AT("...") const u8 XxxTail[2] = {0};` idiom already used throughout src/ is needed whenever the function's own instructions end on a 2-byte-but-not-4-byte boundary AND the ROM has `0x0000` there -- otherwise agbcc's own alignment pads with `0x46C0` (`nop`) and the two bytes mismatch. It must NOT be added when the function already ends flush with its literal pool (MapGenerationRelease), or the section grows past the original size. Two functions were attempted and abandoned rather than forced, both pure register-allocation disagreements with identical logic and (for the second) identical size: SpriteRuntimeGetFields8C4 (0x0808053C, 56 bytes) -- the ROM keeps the *address* 0x03006120 in a callee-saved register and re-dereferences it before writing the third output, while agbcc common-subexpression-eliminates the load in every spelling tried (inline macro at all three uses, a named local, u16* vs s16* out-parameters); short of a `volatile` qualifier that would force three loads instead of two, nothing reproduced it. CopyBytesAdvance (0x0807E738, 52 bytes, the "copy n bytes, return source+n" helper that the 0x7E6xx-0x7F0xx resource serializers call a dozen times, `CpuCopy` above 64 bytes and an inline byte loop below) -- the ROM holds five values (preserved source r5, preserved destination r0, preserved size r4, walking source r3, counter r2 = the incoming size register), and every combination of locals tried either coalesced the preserved size with the counter (52 bytes, right size, wrong registers) or added one `adds rX, rY, #0` too many (56 bytes); the spelling that got closest is `const u8 *in = source; if (size > 64) goto useDma; if (size > 0) { do { *destination++ = *in++; } while (--size != 0); } return in; useDma: CpuCopy(destination, source, size); return source + size;`.

Hidden-code audit, batch C (the 14 candidates in code_0680C0.s/code_0700C0.s/code_0780C0.s/code_0800C0.s from the 43-candidate scan): every one was extracted from baserom.gba and disassembled rather than trusting the .s file's own view, then cross-referenced for callers. Twelve are genuine, coherent compiled functions -- correct prologues, branch targets that stay in range, proper `pop`/`bx` epilogues -- confirming the scan's premise; two are false positives in the "is this address a function *start*" sense. Decompiled, with callers or an unambiguous ABI: 0x0807F3DC is the strongest possible confirmation of the whole technique -- it already had a real C caller (ScriptResourceSetSecond in src/script_resource_handles.c) and even a pre-existing `.thumb_set sub_0807F3DC, 0x0807F3DD` alias in asm/iwram_symbols.s, yet its 92 bytes sat in code_0780C0.s as a bare 23-word `.4byte` run; it decompiled first-try to matching C as ScriptResourceSetStringValue (free the old slot allocation, HeapAlloc strlen+1, strcpy). 0x0807F1B8 had no caller at all, but its entire body is a single tail call into the already-decompiled ScriptResourceSetFirst(context+548, 0, arg), so the argument convention is unambiguous; decompiled as ScriptResourceSetRecord224. Confirmed real but deferred for want of a caller (no way to pin the signature, so no C was written): 0x08068F4C (CreateTask constructor, 0x1A80-byte task state, stores its argument into the task and calls 0x08056F04), 0x0806B98C (high-register prologue, walks an s16 array through 0x080568B4), 0x0806C758 (counts matching entries via 0x08005094 and returns a bool), 0x0806D60C and 0x0806DEC0 (near-identical siblings: CpuFill the 0x18000-byte VRAM block plus five 252-byte sub-blocks of one table, then zero a dozen fields), 0x08075ED4 (large, 68-byte frame, calls 0x0800A1C4 and the already-named RuntimeGetBattleCharacterDefinition; sits immediately after sub_08075EBC's real epilogue, the classic "nothing branches here" shape), 0x08077370 and 0x08077B44 (two more CreateTask constructors, state sizes 0xA8 and 0x338, both storing five caller arguments at task+0x54..0x6C), 0x0807D260 (fixed-point 3-axis rotation math against a sine table at 0x0807D3BC), 0x0807EA90 (hash-chain lookup over the VM context's resource table using the string compare at 0x0808280C). False positives: 0x08081554 and 0x08082390 are each exactly 4 bytes *inside* an agbcc soft-float helper whose real `push {r4, lr} / sub sp, #N` prologue is at 0x08081550 and 0x0808238C -- the `.4byte` run simply began one word late, so the scanned address matched a push encoding without being a function entry. Both bodies are compiler-runtime float comparison code (they thread through 0x08080FC4/0x080819A0 unpackers), not game C, so neither address nor its real start is worth pursuing. One bonus hit outside the candidate list turned up while working on code_0800C0.s: the 28 bytes at 0x080805B4, sitting in the literal-pool `.4byte` run after sub_08080574, are a complete `return *(u32 *)(block+0x800) & (1 << bit)` leaf -- decompiled as SpriteRuntimeTestFlag800. The lesson is that the pool-adjacent `.4byte` runs immediately *after* a labeled function are worth a second look even when they do not start with a push: a leaf function with no stack frame ends in a bare `bx lr` and never produced a push for the scan to find.

REGISTER-HINT CORRECTION (later, after tooling the audit): the two
"Register-forcing cleanup" entries above conclude that a specific list of
functions still genuinely need their register hints. That conclusion was drawn
per function -- every hint in a candidate was dropped at once, and if the ROM
stopped matching the whole set was put back. That only shows that removing
the tested set changes the current C's output. It does not prove that this
function, or any equivalent C reconstruction, needs a hint. Several functions on the "genuinely necessary"
lists turned out to need only a subset: src/nfp.c went from five hints to
three, and src/ncd_sprite.c, src/resource_native.c and
src/sprite_tile_allocator.c each shed one or more, all byte-exact.

tools/drop_register_hints.py does the per-hint version: drop one, recompile that
translation unit, keep the removal only if the machine code is unchanged, and
apply removals cumulatively so interactions are accounted for. Across the whole
build it removed 210 hints that were believed necessary or had never been
tested, taking the audit's hard-rule count from 351 to 157.

Two method points from that pass are worth repeating, because both produced
confidently wrong numbers first: compare machine code rather than the
compiler's assembly text (a removed `asm("" : "+r"(x))` fence also removes the
`.code 16` directives it emitted, so an identical instruction stream reads as a
difference), and remember that fences come in sets -- dropping one while its
partner still pins the schedule changes the instruction order, so each looks
load-bearing alone while the whole set is removable.

Shiftability cleanup, sound players: the fixed IWRAM M4A player objects are
now declared once in `include/sound.h` and used through `gSoundPlayer0` through
`gSoundPlayer8` across the idle-wait, sound-task, and scene-native code. This
replaced every raw player-address cast in those paths with the existing linker
symbols and remained byte-exact. It is a naming and linker-interface recovery,
not an assumption that player storage has become dynamically allocated.

The earlier argument-narrowing probes described specific C candidates, not
universal rules for `s16` parameters. `CreateFieldEventTask` now matches with
`s16` parameters after correcting the task-payload structure and its final
halfword offset. See the field-event constructor findings below and
`docs/AGBCC_CODEGEN.md` for the corrected explanation.

## Map queries and random pools (2026-09-15)

Four assembly ranges (432 bytes) now compile as ordinary agbcc C:

| Address | Bytes | Function | Recovered behavior |
| --- | ---: | --- | --- |
| 080036F0 | 52 | RandomPoolInitialize | Allocate or reuse storage and fill indices 0 through count minus one. |
| 08003724 | 76 | RandomPoolTake | Draw without replacement, using the last live entry to fill the removed slot. |
| 08072924 | 116 | MapCollectAttributePositions | Bounded, row-major exact-attribute search with boolean result. |
| 08072B48 | 188 | MapGenerationFindOverlappingEntry | Inclusive rectangle overlap against active current-field entries. |

The pool functions are called by the 20-entry shuffle at 08056CF8. Empty-pool
draws return element zero without advancing the RNG or decrementing the count;
the caller must still provide readable storage. This behavior is preserved,
not replaced with an invented error sentinel.

Following `AGBCC_CODEGEN.md`, candidates were compiled with the existing flags
and compared with disassembly of `baserom.gba`. In the overlap routine, assigning
the signed bound to a local before subtraction preserves the original value's
register lifetime. No forced-register declarations, assembly fences, inline
instructions, or compiler changes were introduced. Removed assembly includes
the spurious internal `sub_0800376C` label, which was only the pool draw epilogue.

Host coverage exercises allocation/reuse, draw uniqueness, first/last removal,
empty pools, search capacity and scan ordering, out-of-map attributes, mirrored
bounds, touching edges, field filtering, and entry-state narrowing.

## Actor-part value shuffle (2026-09-20)

`GameStateShuffleActorPartValues` at 0x08056CF8 copies twenty signed values to
a local array, draws every array index exactly once through
`RandomPoolInitialize` and `RandomPoolTake`, and writes the randomized order
back in place. Its formerly unresolved call is `HeapFreeDefault`; the raw BL
and following `add sp, #44` shared one emitted word in the old assembly.

The `REFRESH_MAP_VALUES` native-command family previously represented the
resolver and shuffle as two argument-less statements that happened to preserve
the resolver result in `r0`. It now passes `sub_08056E3C(...)` directly to the
typed shuffle function. That explicit nested expression emits the same two
calls byte for byte and exposes the real pointer data flow to contributors.
The resolver itself remains assembly because the natural typed candidates
still allocate its game-state base through different registers than the ROM.

## Field-event constructor: corrected layout and matching C

`CreateFieldEventTask` (0x08061EA8, 120 bytes) is now reconstructed in
`src/map_field.c`. It allocates a 160-byte payload after the 32-byte task
header, binds an object pointer, and stores four signed coordinates plus one
additional signed value whose purpose is not yet known. The payload layout
is documented in `include/map_events.h`.

The old nonmatching structure misplaced the last halfword at task +0xB4;
the ROM stores it at +0xB2. Separating header and payload, using signed
16-bit parameters, and fixing that offset reproduces the original bytes
without pins, barriers, or a compiler change. Both agbcc snapshots matched
the isolated candidate. This supersedes the earlier argument-narrowing
explanation: the original reference layout was also wrong.
## Script frame temporary pools (0x0807EC58)

`ScriptFrameReleasePools` releases two arrays of `{count, data}` records. The
first owns one allocation per active record. The second owns a pointer array
and each non-null allocation referenced by that array. It then clears the
frame's interpreter work state and restores `field084` to the sum of the words
at offsets 0x28 and 0x2C. The function is a byte-exact clean-C match. Its
inner loop requires the element index to be initialized before the moving
pointer is loaded; this is source ordering, not register pinning.

## Engine-root linker symbols

`gScriptContext`/`gScriptBytecodeRoot` name compatible script views stored at
one root slot. `gSpriteEngineState` and `gSpriteRuntime` name the renderer
state and the runtime block it caches. `gMapGenerationRoot` names the existing
main-runtime root. Their linker aliases replace raw IWRAM-address casts in
matching C paths. The Japanese ROM remained byte-identical after the change;
`COMPILER_HINT_CLEANUP.md` records the typed views and host-test handling.

## SpriteUiInitialize (0x08019C08)

The 44 bytes after `sub_08019BD4` were hidden in an eleven-word raw-data run
despite a real caller at 0x08019AD6. The caller establishes a 12-byte state
at its runtime +0x70 field, passes a resource name in r2, and invokes this
five-argument initializer. `SpriteUiInitialize` now records the confirmed
layout: it activates the state, initializes the two byte arguments, sets a
-48 vertical baseline and one active slot, then resolves the supplied name
through `SpriteResourceFindGroup(1, name)`.

The direct structured C form in `src/sprite_ui.c` is instruction-for-
instruction identical to the ROM with the regular agbcc compiler: no register
pinning, inline assembly, or compiler-specific workaround was needed. The
raw run in `asm/code/code_0180C0.s` was removed, its symbol and manifest entry
were added, and `make compare` confirmed the final full-ROM SHA-1.

`SpriteUiSetupDefault` at 0x08019C78 configures the same state for an actor
part. It obtains the actor record, selects the state at its confirmed +0x64
offset, marks it as kind 1, and derives its vertical offset from byte 0x62 of
the default \u00c4RM definition (ID 85), scaled by 60. The straightforward typed
C implementation exactly reproduces all 40 ROM bytes, including the signed
byte multiplication sequence.

## Text encoder helpers (0x0802AD78 and 0x0802AD98)

Two functions in `code_0280C0.s` had been split incorrectly: the analyzer
placed a function label four bytes into the first function, hiding its
prologue in raw words. `CopyTextWithoutTerminator` copies source characters
up to, but not including, the NUL terminator and returns the number of bytes
written. `WriteEngineCharacter` writes one ordinary character or the two
bytes of an engine multibyte character, then appends a NUL terminator. Its
wrapped lead-byte test covers the inclusive `0x81..0x9F` range.

Both are ordinary C in `src/font.c`. The copy routine keeps explicit named
`copy` and `check` labels because this is the natural control-flow shape that
preserves the ROM's separate unsigned load for the stored byte and signed
load for the terminator test. It uses no register constraint or inline
assembly. The compiled objects match 32 and 48 original bytes respectively;
the latter includes its two-byte zero padding.

## Actor-part field 0x80 clear (0x08019818)

`RuntimeClearActorPartField80IfArmFlag20` accepts an actor, part, and signed
ARM ID. It checks bit 5 of byte 0x74 in that ARM definition, then zeroes the
36-byte field at the actor-part record's +0x80 offset when the bit is set. It
returns whether it performed that clear. The C spells the flag test as a
shift-to-sign comparison because that is the compiler's compact expression
of the exact bit test in the ROM; the offsets and shift each have named
constants.

This extraction was also a shared-section case: the raw function was inside
the existing `.rom.000180C0` assembly section. Removing it without a new
`.rom.00019850` boundary shifted the later code and the full comparison
reported 991 changed bytes. Splitting the retained assembly at the next
function's original address restored all placement. The final full ROM
comparison is byte-identical.

## Battle-mode adapters

The three raw wrappers adjacent to `BattleMode4222` and `BattleMode4223`
only differ by the mode passed as their fifth argument to the common
`sub_08042288` implementation. They are now the ordinary typed
`DEFINE_MODE_ADAPTER` calls `BattleMode4221`, `BattleMode4224`, and
`BattleMode4225`. The existing macro emits the original 20-byte wrapper form
for modes 1, 4, and 5 exactly. The assembly after the removed mode-4 and
mode-5 wrappers is explicitly restarted at `.rom.00042288` so its original
address cannot slide.

The same typed wrapper shape also recovered `BattleMode3C04` (0x0803C0AC),
`BattleMode41A1` and `BattleMode41A5` (0x080419F0 and 0x08041A40), and
`BattleMode4AC3` (0x0804AC64). Each has an already-decompiled neighbouring
mode that calls the same implementation with an otherwise identical ABI.
Their C bodies name that implementation and pass only the fixed mode;
`make compare` verified all four wrappers against the complete ROM. The
0x08041A40 extraction also adds an explicit retained-assembly section at
0x08041A54, preserving the following shared implementation's placement.

## Sound IRQ and early-IWRAM control accessors

`SoundGetIrqMode` (0x08001AD8) is the signed-byte reader for the same
`gSoundIrqModeOffset` field that `SoundIrqService` checks before choosing its
DMA/mixer path. Keeping `gIwramBase` and the named offset as separate locals
is ordinary C and preserves the ROM's two literal loads, addition, signed
byte conversion, and literal-pool layout exactly.

Five adjacent raw leaf routines are now named IWRAM control accessors:
`IwramEnableField2870` (0x08001BB0), `IwramClearField2870` (0x08001BC4),
`IwramGetField2871` (0x08001BD8), `IwramGetField2870` (0x08001BEC), and
`IwramSetField2870` (0x08001C00). They respectively set, clear, read, read,
and write the two neighbouring byte fields at fixed IWRAM offsets 0x2870 and
0x2871. The field-level names deliberately retain those offsets because no
caller yet establishes their gameplay role. Retained assembly restarts at
0x08001C14 after their removal, so the following routine remains fixed at
its original address. All six routines were first checked against their
individual objects, then with a complete byte-identical ROM comparison.

## Runtime task constructor at 0x08069DB4

`CreateRuntimeTask69DB4` now contributes its complete 76 bytes from matching
C in [`src/task_constructors.c`](../src/task_constructors.c). It allocates a
0x7038-byte main-task-manager child task for `sub_08069E00`, stores its parent
work block at child-task offset +0x11CC, sets the parent's +20 halfword to 20,
and records parent +0xA90 at child-task offset +0x11D0. The worker remains
assembly, so unresolved fields keep offset-based names.

The former nonmatching source used unrelated pointer casts. That allowed
agbcc to assume the parent-state store could not affect the child's stored
parent pointer, forward the original argument, and derive +0x11D0 by adding
four to the already-live +0x11CC offset. A partial union containing parent and
child views expresses the observed aliasing relationship. The compiler then
reloads the parent through +0x11CC and loads both large child offsets
independently, exactly matching the ROM. The implementation uses named task
manager and callback symbols and remains shiftable; it needs no raw address,
`volatile`, register pin, or inline assembly.

## Link-runtime flag accessors

`RuntimeTestFlag` (0x08004D90) reads a selected bit mask from byte +3 of the
allocation stored in the fixed IWRAM pointer `gLinkRuntime`. Declaring its
public argument full-width and narrowing it into a local reproduces the ROM's
argument copy and register allocation without compiler hints. Its caller-side
adapter, `RuntimeTestFlagU8` (0x08005094), narrows both the argument and return
value and also compiles byte-exactly.

Naming the fixed 0x03004014 slot also removed that raw address from the two
existing matching accessors that use it. The symbol is now defined beside the
other IWRAM roots in `asm/iwram_symbols.s` and declared in
`include/runtime_state.h`. Both newly recovered functions replace raw
assembly, with retained assembly restarted at 0x08004DA8 and 0x080050A8.

## Map coordinate task constructor

`CreateMapCoordinateTask` (0x0806C7AC) creates a 16-byte main-manager task
for `sub_0806C7EC`, stores its signed tile coordinates at task offsets +32
and +36, and adds one pending script task. Its script-native caller now uses
the named function through `include/task_constructors.h` rather than an
address-derived placeholder declaration.

The original function's in-place signed extension is reproduced by declaring
the coordinates as `s16` parameters and copying them into `s32` locals before
task creation. This is ordinary C and produces the exact ROM instructions;
the earlier `#ifdef NONMATCHING` wrapper and its duplicated assembly have been
replaced by the matching implementation.

`RuntimeAreFirstFlagsSet` (0x0806C758), immediately before the coordinate
constructor, is also matching C now. It tests each primary-runtime flag below
a caller-supplied count and returns whether all of them are set. The ROM uses
16.16 counters for both the scanned index and number of set flags; the C keeps
that representation explicit through `FIXED_16_16_ONE` rather than replacing
it with superficially equivalent integer counters that compile differently.

The constructor's `MapCoordinateTask` worker (0x0806C7EC) is also fully
decoded. Stage 0 maps five command modes onto field-event parameters at the
fixed field coordinates (204, 92), stage 1 waits for the child event's
completion word, and stage 2 reports the signed result, balances the script's
pending-task count, and finishes. The two identical mode-0 and mode-1 case
bodies remain separately written because that is the natural switch form that
reproduces the ROM's two distinct jump-table destinations. The task header's
previously anonymous +14 halfword is now named `EngineTask.stage` while
preserving the established 32-byte ABI.

## Message-window graphics loader

`DialogueLoadWindowGraphics` (0x08011718) configures KMP viewport slot 3 for
the ornate message window stored as `MWA.KMP`. It always points the viewport
at BG character block 3 and passes its first argument through as the KMP plane.
When its second argument is nonzero it loads both the palette and tile members;
when zero it reconfigures the viewport using graphics already in VRAM.

The previously anonymous string at 0x08086D78 is now the linker symbol
`gMessageWindowMapResourceName`. The C ternary for the load flags naturally
reproduces the ROM's branch and stack argument stores, including its literal
pool and two-byte alignment tail. All assembly callers now reference the named
function, and the complete 52-byte raw assembly body has been removed.

`DialogueCreatePromptTask` (0x08011A08) is the corresponding dialogue-prompt
constructor. It creates a 56-byte main-manager task, initializes the embedded
52-byte NCD sprite, selects the `CURSOR` group from sprite resource zero, sets
its initial container/group/animation/frame tuple, and adds one pending script
task. The resource name at 0x08086D80 is now
`gDialogueCursorResourceName`. The constructor's entire 88-byte body is
matching C; `DialogueCommandPrompt` calls it by name while the prompt worker at
0x08011A60 remains assembly.

The prompt worker was decoded far enough to establish its behavior. Stage zero
waits for A, clears 3072 bytes of message-window tiles with pattern
`0x11111111`, reloads the MWA background, releases the cursor allocation, and
advances to stage 16. Stage 16 balances the pending-script count, reports -1,
and finishes. Other stages position the cursor 212 pixels right and 36 pixels
below window record 3 before advancing and queueing its NCD animation. A
straightforward C implementation produces the same 148 bytes of operations but
orders its basic blocks differently, so the worker remains assembly rather
than using control-flow tricks. This also exposed and corrected the parameter
names of `ScheduleVramFillTask`: its payload is destination, byte count, then
fill pattern, matching the eventual `CpuFill` call.

## Runtime startup and input-wait task

Three additional raw assembly ranges now compile as ordinary, byte-identical
agbcc C. `RuntimeStart` (0x08004EDC, 28 bytes) runs the shared runtime setup,
sets the primary runtime header's active halfword, and clears its frame
counter. Modeling those first eight bytes as `struct RuntimeHeader` is also
what makes agbcc allocate the zero constant in the same register as the ROM;
no register hint is needed.

`InputWaitTask` (0x080053B4, 48 bytes) is the worker created by
`CreateInputWaitTask`. The constructor's first two parameters are now
correctly named `inputSlot` and `keyMask`: the worker passes the latter as the
mask and the former as the input-state index to `KeyInputConsumePressed`.
After a matching press it balances one pending script task, writes -1 to the
optional completion word, and finishes. A typed four-byte task payload
replaces the previous anonymous offsets.

`RuntimeClearOffsetBuffer` (0x08008668, 28 bytes) clears the 76-byte secondary
runtime block beginning at +0xE50. This is the same block exposed by
`RuntimeGetBufferE50`; `RuntimeAddOffsets` updates its first two words. The
offset-based name is retained because the gameplay meaning of the remaining
words is not yet established. All three functions passed the complete ROM
comparison after their assembly bodies were removed.

## KMP draw dispatch and background attribute enables

`KmpDrawViewport` (0x080028C8, 36 bytes) now gives eleven assembly callers a
named renderer entry point. It skips empty viewport slots and dispatches a
loaded slot through the regular or alternate draw path according to the
signed `renderMode` byte. This is distinct from `KmpRenderViewport`, which
updates the viewport from 16.16 map coordinates before drawing.

`ApplyTileRemainderMask` (0x080023B0, 40 bytes) masks the unused packed 4bpp
pixels at the end of a tile fragment. Its nine-entry mask table at 0x081ACB58
is now the typed C array `gTileRemainderMasks`, covering zero through eight
retained nibbles. The helper calls the original eight-word ARM mask routine
through agbcc's normal `_call_via_r2` interworking helper. Both routines now
have descriptive symbols; the ARM body remains honest assembly. This removes
a raw ROM table and a hardcoded function address while preserving the exact
interworking sequence.

The `BgIntAttr`, `BgSetAttrEnable`, `BgGetAttrEnable`, and
`BgSetAttrEnables` native names identify the game-state bank at +0x12C as
10,000 background-attribute enable bits. Three newly decompiled functions
initialize all 1,250 bytes to enabled, set one bit, or set an inclusive range;
the existing test helper is renamed `GameStateTestAttributeFlag`. The range
implementation uses a separate local for the normalized Boolean value. That
ordinary source shape naturally preserves the ROM's `r5`/`r6`/`r7`
allocation, so no register pinning or inline assembly is involved.
The original native table maps both `BgSetAttrEnable` and
`BgGetAttrEnable` to the setter adapter at 0x08012994; the separate test
adapter exists at 0x080129A4 but is not selected by that table. The C table
keeps this cartridge behavior exactly rather than silently correcting it.
Hidden-code audit, consumable-inventory snapshot: ROM
0x080571E8..0x08057218 was emitted
as twelve anonymous `.4byte` values in `asm/code/code_0500C0.s`, but direct
Thumb disassembly shows a complete function. `ConsumableInventorySaveSnapshot()`
copies 512 bytes from game-state offset `0x31D0` into the snapshot at
`0x33D0`; it is the exact inverse of the adjacent
`ConsumableInventoryRestoreSnapshot()`. The two functions
compile from the same shiftable `ORDERED_GAME_STATE_BASE` and `CpuCopy()` C
shape with only their source and destination offsets exchanged. The known
caller at 0x0806CC06 and the adjacent snapshot call now branch to the named
symbols instead of embedding unresolved BL halfwords. The 48-byte function,
its manifest entry, and both renamed calls pass `make compare` with SHA1
`5ed178bfbdf459867d64e5b91a9d9c72654e4051`. This confirms that anonymous
word runs inside `asm/code` must be audited as possible Thumb before being
classified as data; valid prologue/call/epilogue structure and a mirrored
neighbor provided stronger evidence here than the original splitter labels.
This pass also corrected the project-local `CpuCopy` declaration: ROM
0x08001EB4 writes through r0 and reads through r1, so its ABI is
`CpuCopy(destination, source, size)`. Earlier source had the two pointer names
reversed; the generated bytes were unaffected because both arguments are
pointers, but the comments and map-buffer direction were semantically wrong.

## Archive loader is one state-machine function

`ArchiveTaskStep` spans ROM 0x08027DE0..0x08028008. The former
`LoadArchiveEntry` label at 0x08027EAE and `sub_08027F02` at 0x08027F02 are
internal blocks, not callable functions: neither has a prologue or independent
return, and no call targets either address. Their false function symbols have
been removed. [`src/nonmatching/archive.c`](../src/nonmatching/archive.c) now
contains the complete ordinary-C state machine rather than stopping after its
abort path.

State 1 frees the prior tile buffer, derives its byte size from the current
20-byte entry and the header's 4bpp/8bpp flag, allocates a replacement, and
dispatches raw, BIOS RLE, or BIOS LZ77 decoding. State 5 applies either the
64x64 or 32x32 map-transfer path, queues an asynchronous tile copy, copies the
palette unless the archive declares it shared, advances the entry, and returns
the task to state 0. Status bit 0 gates each step; bit 12 marks completion and
bit 15 records allocation failure. Both stop bits use the same cleanup path.

The C currently differs only in agbcc register allocation and remains honestly
nonmatching. It uses named IWRAM linker offsets, typed archive/task structures,
and named callees, with no fixed ROM address, forced register, `volatile`
optimizer barrier, or inline assembly. The reconstruction also confirmed that
`CreateCopyTask` stores `destination, source, size`, matching the underlying
`CpuCopy` ABI; its old parameter names described those first two arguments in
reverse. The normal build still matches SHA1
`5ed178bfbdf459867d64e5b91a9d9c72654e4051` after that naming correction.

## Dead identity-lock stores recover four sound functions

`SoundPlayerResume`, `SoundPlayerFadeOut`, `SoundPlayerFadeOutTemporary`, and
`SoundPlayerFadeIn` now compile from clean C in `src/sound_m4a.c`. Their
earlier reconstructions omitted MusicPlayer2000's `ident++`/restore lock pair
because the ROM contains no corresponding stores. The old compiler removes
those stores in call-free helpers, but the authentic source operations still
affect lifetime analysis before elimination and make it retain the ready
signature in r3. Restoring that source-level protocol produced all four ROM
functions exactly, including literal pools and alignment, without a register
pin or scheduling fence. This is a useful warning for other library-derived
near matches: source eliminated from the final instruction stream can still
determine allocation, especially when neighboring functions reveal a shared
locking convention.

## Source lifetime recovers SpriteFixed8Multiply

`SpriteFixed8Multiply` at 0x0807D8F8 now compiles byte-identically from clean
C in `src/sprite_math.c`. Earlier attempts let the multiplication result die
after its sign comparison, so agbcc coalesced it with the rounded result and
omitted the ROM's `r0` to `r1` copy. Reusing the multiplication-result variable
for the final shifted value keeps that source value live across the rounding
step and naturally produces the required copy. This removed both the honest
assembly fallback and `src/nonmatching/sprite_fixed8_multiply.c`; it requires
no register pin, inline assembly, volatile access, or hardcoded address.

## Source order recovers StartSongOnFreePlayer

`StartSongOnFreePlayer` at 0x08005F7C now compiles byte-identically from clean
C in `src/scene_native.c`. Its former C reconstruction initialized the player,
song, and order table pointers before filling its local array of nine player
objects. agbcc legally scheduled those literal loads before the array stores,
so the old matching version needed an empty assembly fence and was later moved
to honest assembly. Filling the array first and assigning the pointer locals
afterwards makes the normal optimizer emit the ROM's exact schedule. Explicitly
initializing the loop counter before the pointer assignments also reproduces
the remaining setup order. The result uses only named symbols and ordinary C;
the assembly body and `src/nonmatching/sound_player_select.c` are gone.

## Dereference lifetime recovers RuntimeGetLinkActivityState

`RuntimeGetLinkActivityState` at 0x08004DA8 now compiles byte-identically from
clean C in `src/runtime_core.c`. The old nonmatching version initialized a
global-slot pointer and the +0x130 field offset together. agbcc consequently
put the slot in r4, put the offset in r5, and scheduled the offset calculation
before the first dereference. The ROM instead keeps the slot in r5 and the
offset in r4. Assigning `runtime = *root` before initializing the offset
expresses the missing lifetime: the compiler must perform the dereference
first and then naturally chooses the ROM's registers and schedule. Explicit
`active` and `inactive` labels reproduce the ROM's return-block order and
literal-pool position. This also confirms that `sub_08004DBC` was an internal
branch label rather than a function. The stale nonmatching file and both raw
assembly labels were removed, and callers now use the named header prototype.

## Record typing recovers IwramSetFlags0810

`IwramSetFlags0810` at 0x08006ADC now contributes its full 252 bytes from
clean C in `src/runtime_accessors.c`. It sets or clears bits 8 through 11 in
the fixed IWRAM word at +0x810 according to a mode from 0 through 3. The
earlier scalar `u16 *` reconstruction was logically correct, but agbcc loaded
the word into r1 and copied the constructed bit from r3 into r2; the ROM uses
r2 for the word and r1 for the result.

The fixed word is now represented as the `value` member of a partial
`struct IwramFlags0810`. Applying the same compound OR/AND operations through
that member gives agbcc the original register lifetimes and reproduces every
case, shared tail, literal pool, and branch byte-for-byte. This is a data-model
correction rather than a compiler hint: it uses named bit masks and a named
symbol, and needs no volatile access, register pin, inline assembly, or raw
address. All assembly callers now branch to the C symbol, and the obsolete
nonmatching source and raw function body were removed.

## MusicPlayer2000 provenance resolves SoundTrackReleaseChannels

The 104-byte routine at 0x08078644 is now named
`SoundTrackReleaseChannels`, and its indirect-call helper at 0x08078634 is
named `SoundCallViaR3`. The routine releases every PCM or CGB channel linked
from a sequence track, disables an active CGB oscillator through the sound
driver callback, clears both sides of the track/channel relationship, and
leaves the track's channel head null.

This routine is an instruction-for-instruction copy of Nintendo
MusicPlayer2000's `TrackStop` in `pret/pokeemerald/src/m4a_1.s`. The exact
agreement includes the initial `tst`, the channel-type mask in r3, the callback
loaded into r3, and the local `bx r3` trampoline. Those were precisely the
details that ordinary-C probes could not reproduce together. This evidence
changes the classification: it is preserved library assembly, not a C
function waiting for a compiler-shape trick. Its speculative
`src/nonmatching/` reconstruction was therefore removed. Keeping this body in
named assembly follows the PRET standard: exact matching takes priority, and
genuine hand-written assembly must not be disguised as forced or artificial C.

## Shared-word recovery for GameStateAddResourceCounter

`GameStateAddResourceCounter` at 0x080562C8 adds a script delta to the u32
resource counter at game state +0x38BC, then clamps the unsigned result to
999999. The ROM reloads the game-state pointer and counter after the first
store instead of forwarding the value already held in a register.

A union of the typed game-state pointer and its raw word initially made agbcc
retain the reloads and emit identical bytes. That union did not model a ROM
operation; it only changed alias analysis and was correctly rejected.

The missing source model is the engine's shared 32-bit storage view. Declaring
the IWRAM root slot as `u32 *` means the counter's u32 store can alias the root
word. agbcc must then reload the runtime address before testing the counter,
which naturally reproduces the ROM's r2/r3/r4 allocation and all 60 bytes.
The loaded word is cast to the decoded `GameStateResourceCounter` only when its
field is accessed. A `PRET_PTR_INT_OK` note records the raw-word operation,
the reload at 0x080562DC that proves it, and why an ordinary typed root would
lose the required alias relationship. The obsolete assembly body and
nonmatching candidate were removed.

The sibling getter at 0x08056290 is now also byte-exact. Its original shape is
different: it stores the fixed IWRAM root-slot offset `0x3FDC` in a named local,
forms the root pointer from `gIwramBase`, dereferences the root, and only then
assigns the resource-counter field offset. Those ordinary lifetimes give agbcc
the ROM's r4 root slot, r3 field offset, and r2 temporary counter address. The
layout constant is centralized as `GAME_STATE_ROOT_IWRAM_OFFSET`; it is a RAM
structure offset rather than an absolute ROM address.

## Actor accessors recovered from raw word regions

Two regions in `asm/code/code_0080C0.s` that were emitted as anonymous
`.4byte` data are compiled Thumb functions:

- `RuntimeActorSetField358` at 0x08009778 is the missing setter paired with
  `RuntimeActorGetField358`. It indexes the 1672-byte actor records and stores
  a halfword at record offset `0x358`.
- `RuntimeActorHasPartField37Value6` at 0x08009868 scans the four 168-byte
  records returned by `RuntimeGetActorRecord`. It returns true when a record's
  first signed byte is nonzero and its signed byte at `+0x37` equals 6.

Both routines compile byte-for-byte from ordinary C without register hints,
inline assembly, raw addresses, or volatile qualifiers. The second conversion
also exposed a section-boundary rule for mixed assembly/C regions: after
removing a raw function body, the following assembly function must begin in a
section named for its own ROM offset. Otherwise it remains attached to the
removed function's old section and the linker places it at the earlier
address, shifting every intervening section. `sub_080098A0` therefore begins
in `.rom.000098A0` explicitly.

The same audit then recovered six more functions from the actor-part accessor
cluster at 0x0800A3B8..0x0800A668. They set or get the paired 32-bit values at
record offsets `0x18/0x1C` and `0x20/0x24`; the two fixed-point setters shift
their integer inputs left by 16 before storing. All six share the address
calculation already established by `RuntimeGetActorRecord`: a 1672-byte actor
stride, `0x120` actor header, 168-byte part stride, and `0x23C` part-table
offset. Naming those four layout constants and retaining the original
statement order reproduces 304 bytes exactly from clean C.

The signed-halfword pair readers at 0x0800A3EC and 0x0800A4B8 remain in
assembly. Ordinary typed loads followed by halfword stores let agbcc reduce
the ROM's signed `ldrsh` operations to unsigned `ldrh`; no artificial
`volatile` qualifier or register hint was accepted. Their regions were split
at their real function boundaries so later C sections remain shiftable.

## Named runtime-record constructor recovered from raw words

The 52-byte region at 0x080073DC..0x08007410 was previously emitted as thirteen
anonymous `.4byte` values. Decoding those words as Thumb instructions revealed
`CreateNamedRuntimeRecordTask`, a task constructor that allocates 32 bytes of
task-specific state for `sub_08007410`, copies the supplied resource name to
task offset 36, and returns the new task. The function has no direct `bl`
reference or obvious stored function pointer in the ROM, so its argument ABI
was recovered from the body: r0 is the source string and r1 is the optional
task completion pointer passed through to `CreateTask`.

The recovered function now compiles instruction-for-instruction from ordinary
C in `src/task_constructors.c`. Its name-buffer offset and payload size are
named constants, and it uses the existing `gMainTaskManager`, `CreateTask`, and
`strcpy` symbols. It contains no absolute address, forced register, inline
assembly, fake volatile access, or optimizer-only branch. The following
assembly begins in an explicit `.rom.00007410` section so removing the raw
words does not make later code depend on this function's size. The complete
ROM still matches SHA-1 `5ed178bfbdf459867d64e5b91a9d9c72654e4051`.

## Allocator leads resolved without hints

A typed `PmbDeckArguments` record was a useful intermediate clue for
`ScriptNativePmbDeckMake`: it produced the correct r5 input and r4 output
cursors, but agbcc hoisted the entries pointer above the clear loop. A
redundant unreachable conditional could suppress that optimization, but was
correctly rejected under `PRET_STANDARDS.md`. The final matching source instead
models the packed destination with `outputIndex` and the input as
`args[i + 1]`; ordinary loop-strength reduction then produces both target
cursors at the correct point with no hint or fake dependency.

For `GameStateGetResourceCounter`, grouping the root slot and field offset in a
two-member aggregate produced the ROM's r4/r3 allocation, but kept the final
counter address in callee-saved r5 and changed the prologue. That clue led to
the clean match described above: a named numeric root-slot offset plus the
actual dereference/field-offset statement order. Both functions are now
matching C, and the failed intermediate shapes remain documented because the
same lifetime patterns recur in other agbcc allocator mismatches.

## Field-event constructor recovered from raw words

The 44-byte region at 0x08065E88..0x08065EB4 is another task constructor that
the original disassembly classified as data. `CreateFieldEventModeTask`
narrows its first argument to a signed halfword, creates a 32-byte task for
the callback at 0x08065EB4, stores that mode at task offset 52, and returns
the task pointer. Its second argument is the optional completion word passed
to `CreateTask`.

The direct C translation reproduces every instruction and literal without a
register hint, inline assembly, raw address, volatile access, or dead branch.
The callback now begins in `.rom.00065EB4`, preserving its independent section
boundary after the raw constructor words were removed. The exact signature is
`s16 mode`, with that parameter first copied into an ordinary `s32` local. This
is why agbcc emits the ROM's in-place signed extension in r4; an `s32` argument
cast in the body uses r0 as a scratch, while storing the `s16` parameter
directly lets the compiler reduce the extension to an unsigned one.

The same raw-code pass confirmed 0x08056578 as a 128-byte compactor for the
444-entry signed-halfword table at game-state offset 0x2E58. It clears a
444-element stack array, copies nonzero entries into it in order, and writes
the whole array back, leaving zeros after the packed entries. Separate lexical
scopes for the read and write loops recover the first loop exactly: they keep
its 16.16 induction value in r3, step in r5, limit in r4, source in r2, and
destination in r1. A union view of the root slot also preserves the write
loop's per-iteration root reload. The remaining write-loop difference is a
swap of the two low-register temporaries used for the index and destination
address. Because no clean type or lifetime found so far resolves that swap,
the function remains raw bytes rather than being promoted with a register pin
or artificial volatile access.

## Battle sprite-effect constructors recovered from raw words

The raw-word regions at 0x08077370..0x080773F4 and
0x08077B44..0x08077BC4 are complete task constructors, not data or literal
pools. They are now `CreateBattleSpriteEffectTask` and
`CreateLargeBattleSpriteEffectTask` in `src/task_constructors.c`. Both choose a
task manager from `gSecondaryRuntime + owner * 32`, retain three caller values,
convert the caller's 16.16 X/Y coordinates to signed pixel coordinates, and
resolve two named sprite-resource groups. The smaller task allocates 0xA8
bytes, uses `77A03_` with `SP_BA04`, and stores its seventh argument at state
offset 0xA4. The larger task allocates 0x338 bytes and uses `77A03_` with
`TEST_E02`.

The three embedded resource names at 0x0808951C, 0x08089524, and 0x0808952C
now have real in-stream labels (`gResource77A03`, `gResourceSpBa04`, and
`gResourceTestE02`). C therefore refers to relocatable symbols rather than
absolute ROM addresses. Partial task-state structures document every known
field while leaving callback-owned spans unnamed until those callbacks are
decompiled. Both constructors compile instruction-for-instruction with normal
agbcc C: no register pins, inline assembly, volatile qualifiers, dead branches,
or fixed addresses are involved. The rebuilt ROM remains byte-identical with
SHA-1 `5ed178bfbdf459867d64e5b91a9d9c72654e4051`.

## Script resource removal root alias corrected

`ScriptResourceRemove` (0x0807EA8C..0x0807EB18) had a complete C
reconstruction hidden behind `NONMATCHING`, but that reconstruction declared
three artificial globals for its lookup, bucket-head update, and heap access.
The ROM reads the same `gScriptBytecodeRoot` in all three places. Expressing
that real alias relationship lets agbcc retain the root-slot address in r2
across the head-bucket update and the following `HeapFree`, exactly matching
the original control flow without register hints or volatile accesses.

The 140-byte raw-word body is now replaced by `ScriptResourceRemove` in
`src/script_resource_table.c`, and the hash-table API has normal prototypes in
`script_bytecode.h`. This is another case where decompiling the surrounding
global relationship solved a register-allocation mismatch: treating identical
storage as separate globals hid the lifetime that the original C naturally
gave the compiler. The full ROM remains byte-identical.

## Sprite runtime coordinate commands matched from the VM type

`ScriptNativeSetRuntimeCoordinate` (0x08005C88) and
`ScriptNativeGetRuntimeCoordinate` (0x08005CDC) were complete guarded C
reconstructions whose only structural mismatch came from declaring the VM
argument array as signed. Their selector is a `u32`: with that real type,
agbcc lowers the cases for selectors 0, 1, and 2 to the ROM's unsigned
`cmp`/`bcc` chain. Both commands now compile byte-identically from ordinary C,
replacing 156 bytes of assembly. The old duplicate nonmatching sketches of
the already-matched `RuntimeGetRecord17C`, `ItemGetField78`, and
`ItemGetField7C` were removed at the same time so they no longer imply that
those functions remain unresolved.

## Task payload bases resolve two constructor mismatches

`CreateSceneModeTask` (0x080061F0) now compiles exactly from a signed 16-bit
mode parameter and an ordinary 112-byte task allocation. Copying that parameter
to a signed 32-bit local gives agbcc the ROM's in-place sign extension. The two
zero bytes immediately after the function are alignment data, represented by
the explicit `CreateSceneModeTaskTail` object instead of being hidden in an
assembly body.

`CreateEncounterSetupTask` (0x0806FA94) also matches once its final word is
expressed through the actual payload base. `CreateTask` returns the 32-byte task
header, so the callback-owned 368-byte allocation begins at `task + 32`; the
stored setup value is at payload offset 336. Writing the field through that
base prevents agbcc from treating the allocation size and the final absolute
task offset as one retained value. It therefore keeps the caller's setup value
in r4 and reconstructs the offset after `CreateTask`, matching the ROM without
a register hint. The callback begins in its own `.rom.0006FAC4` section so the
replacement remains shiftable. Both changes preserve the exact ROM SHA-1
`5ed178bfbdf459867d64e5b91a9d9c72654e4051`.

## ARM and consumable purchase path recovered

The raw 128-byte function at 0x0805427C is now
`TryPurchaseArmOrConsumable`. It verifies the shared resource counter against
the selected entry's cost, checks whether the relevant inventory can accept
the entry, deducts the cost, and records the purchase. Its three documented
results distinguish success, insufficient resources, and a full inventory.

The two callers at 0x080613B2 and 0x08064B98 now use relocatable named calls;
the first had been split across two raw word directives. The function uses
the existing ARM definition and game-state APIs, named result and sentinel
constants, and an explicit signed-16 interpretation of the copy total. That
cast reproduces the ROM's narrowing while retaining the callee's correct
`s32` prototype. The false internal `sub_080542CE` label is gone, the next
assembly function starts at its true 0x080542FC boundary, and `make compare`
retains SHA1 `5ed178bfbdf459867d64e5b91a9d9c72654e4051`.

## Large task payload constructor recovered

The 128-byte raw region at 0x08062304 is now `CreateTask62304`. It allocates a
0x25F4-byte task payload for `sub_08062384`, retains its owner, advances that
owner to stage 9, derives a resource at owner offset 0xA90, and asks
`sub_080565F8` to select an entry. The selected signed value is cached; values
above 5 use fallback entry 6.

The recovered payload structure places the owner, resource, selection, and
fallback inside the allocation rather than exposing task-relative arithmetic.
Reading the owner back from its initialized payload field is required to
reproduce the original source lifetime and exact agbcc output. The raw body is
gone, the following callback starts in its true 0x08062384 section, and the
sole caller at 0x08055AAE now uses a relocatable `bl CreateTask62304` despite
straddling two old word directives. `make compare` retains SHA1
`5ed178bfbdf459867d64e5b91a9d9c72654e4051`.

## Battle task records recover four constructor matches

The constructors at 0x08026140 and 0x08027894 initialize the same logical
record shape at different offsets: owner, primary-side flag, slot, reset byte,
and a sprite resource-group index. Raw byte indexing let agbcc reuse the slot
address for the adjacent flag and produced a different instruction sequence.
The partial `BattleNamedTaskA` and `BattleNamedTaskB` structures express the
callback-owned layouts directly. Their member accesses now reproduce both ROM
functions exactly and document the previously anonymous fields.

The object-motion constructors at 0x0801B7FC and 0x0801B8AC share a task
payload containing an object pointer and two signed halfwords. Representing
that payload as `ObjectMotionTaskState` gives agbcc the ROM's literal and zero
lifetimes, resolving both matches. The object's known signed halfwords are
also recorded in `MotionObject`. The second constructor keeps its flag update
as a byte access with named offset and mask constants: using a typed object
member there changes agbcc's alias assumptions and retains an extra task-state
base register, while the named byte access states the same verified layout
without an absolute address or compiler hint. All four following callbacks
begin in independent ROM sections, so the new C remains shiftable.
### Battle-mode and group/variant task records recover four constructors

Four guarded constructors proved to have stale nonmatching status once their
task fields were modeled according to the callbacks that consume them:

- `CreateBattleModeTask4AC` (0x0804AC8C) already compiled instruction-for-
  instruction from its ordinary C body. Its old assembly included the false
  internal function label `sub_0804ACE4`; that label disappeared with the
  duplicated body.
- `CreateBattleModeTask4E6` (0x0804E668) matched after its signed mode,
  retained resource pointer, and two-entry `empty` array were represented by
  one partial `BattleModeTask4E6` structure. Writing the backward fill as
  `end = task->empty`, then initializing the sentinel, then setting
  `cursor = end + 1` naturally reproduces the ROM's register allocation.
- `BattleObjectCreateTask` (0x0802D3C0) and `BattleTaskACreateTask`
  (0x0804A720) share the same 300-byte payload layout. Converting their fifth
  and sixth arguments to the signed 16-bit values actually stored by the task,
  and expressing the terminal sentinel as the family's one-entry backward
  fill, gives the original `r9`/`r8`/`r7` lifetimes without register hints.

`CreateBattleModeTask4E6` also has an intentional two-byte zero tail. A plain
`const u8[2]` in the function's section preserves it; leaving alignment to the
assembler emits a Thumb NOP (`c0 46`) instead. All four functions are clean,
shiftable C and pass the full byte-for-byte ROM comparison.

### Large battle-task constructor family recovered

Five large constructors—`CreateLargeBattleTask31C`,
`CreateLargeBattleTask35B`, `CreateLargeBattleTask378`,
`CreateLargeBattleTask3FF`, and `CreateLargeBattleTask4DC`—shared one stale
nonmatching macro. The provisional macro reused integer locals for the result
pointer and several field offsets. That obscured the original source
lifetimes, leaving the returned task in r2 and rotating the sentinel loop's
value, counter, and cursor registers.

The matching family keeps the caller's resource pointer as a resource pointer,
writes the named owner/slot/side/resource offsets directly, then initializes
the one- or two-word empty range with separate `emptyValue`, `remaining`, and
`cursor` locals. This ordinary shape naturally retains the task in r1 and
reproduces every shifted immediate and backward-fill instruction in all five
ROM bodies. Their duplicated assembly and the disassembler's internal false
labels were removed. The full ROM comparison remains byte-identical.

### KMP resource loader matched after removing false volatility

`KmpLoadResource` (0x08003178) now compiles byte-identically from its full
264-byte C implementation. The previous reconstruction marked the ordinary
`plane` value as `volatile`; that qualifier had no runtime justification and
made agbcc allocate the final IWRAM-base literal to r0 instead of the ROM's r2.
Removing it produces the complete original instruction stream directly.

The loader now documents the whole map-graphics path in matching C: optional
palette-bank upload, optional raw or LZ tile upload, 0xFC-byte viewport-slot
selection, 0x800-byte screen-buffer selection, viewport initialization, and
the per-slot palette/tile offsets. All pointers use archive, runtime, and IWRAM
symbols rather than fixed ROM addresses, so the reconstruction remains
shiftable. The old assembly body is gone and the full ROM hash still matches.

### Archive loader state machine recovered from one continuous function

`ArchiveTaskStep` (0x08027DE0) is one 552-byte task callback, not the three
functions suggested by the old recursive-descent labels at 0x08027EAE and
0x08027F02. The reconstructed state machine frees aborted allocations,
decodes raw/RLE/LZ77 tile payloads in stage 1, commits 32x32 or 64x64 maps and
their palettes in stage 5, and advances all other stages.

Two source details completed the byte match. First, the ROM recomputes the
20-byte entry address after calls rather than retaining an entry pointer; the
direct indexed accesses expose those real lifetimes. Second, the heap handle
is formed from the IWRAM base plus the named `OBJECT_HEAP_ROOT_OFFSET`. A
scoped numeric offset produces the ROM's r2/r7 scratch allocation, whereas an
equivalent linker-symbol expression rotates the call registers. The result
uses ordinary structured C, has no volatile or register hints, and retains
separate linker-based placement through `AT("00027DE0")`.

Hidden-code audit follow-up: the 48-byte raw-word run at 0x08002158 is now
the byte-exact `IsMainMountName` in `src/runtime_leaf.c`. Forced-Thumb
disassembly revealed two `strcmp` calls against the built-in mount names
`SYSTEM` and `MAR`; the routine returns true only for `MAR`. Expressing the
two tests as early returns reproduces the branch layout and literal pool
exactly. The strings are referenced through `gSystemMountName` and
`gMainMountName`, so the C contains no ROM address. The former `.4byte`
body was removed and the following raw region now starts at its true
0x08002188 boundary.

The same audit confirmed that the raw run beginning at 0x0800DCF8 is also
code: a direct BL at 0x0800E03A reaches it. It creates a 32-byte task state,
stores six caller values, adds one or two pending-task counts, initializes
the task, and returns it. A typed reconstruction reproduces all state writes
and control flow, but agbcc loads the fifth stack argument into r6 before
`CreateTask`; the ROM instead reserves r6 for the callback literal and loads
that argument after the call. Function-pointer locals, typed and old-style
prototypes, explicit THUMB-bit expressions, and declaration-order variants
did not recover that allocation. The raw code remains until a natural source
shape is found.

Hidden-code audit follow-up, 0x08004E88: the 84-byte raw-word run between
`RuntimeReleaseField17C` and `RuntimeStart` is the complete
`RuntimeHistoryPush` function, including its two-byte zero alignment tail.
It maintains a ten-entry circular history: copy currentIndex to previousIndex,
increment currentIndex modulo ten, then copy a 24-byte entry into the selected
slot. The cursor fields are signed bytes at history offsets 0xFA and 0xFB.

The final byte match established a useful source distinction. A whole-struct
assignment is logically equivalent but agbcc emits two three-register block
transfers. Six word assignments through advancing typed cursors produce the
ROM's exact one-register `ldmia`/`stmia` sequence without a compiler hint or
false qualifier. The former `.4byte` body is gone, the record/history layouts
and counts are named in `runtime_state.h`, and `make compare` retains SHA1
`5ed178bfbdf459867d64e5b91a9d9c72654e4051`.

## Palette interpolation constructor recovered from raw words

The 120-byte raw-word region at 0x0800382C is
`CreatePaletteInterpolationTask`. It allocates a 20-byte state for the callback
at 0x080038A4, normalizes a zero duration to one frame, packs the palette bank
and index, and records two palette buffers. Its transition uses 8.24 fixed
point: `blend` begins at `0x01000000`, while `blendStep` is
`-0x01000000 / remainingFrames`. The differing signs are behavior, not merely
a code-generation detail; using the positive initializer in both expressions
would make the callback move away from its termination value.

The recovered structure and named constants now live in
`src/palette_tasks.c`. The callback's former address-only name was replaced by
`PaletteInterpolationTask`, and the following assembly was split into its true
`.rom.000038A4` section. `make compare` confirms the exact ROM SHA1, with no
register hint, inline assembly, volatile qualifier, or fixed address in the
new C.

The neighboring raw constructor at 0x08003438 has also been decoded
semantically but is not promoted yet. It either performs an immediate
halfword-array interpolation/copy or creates a 28-byte delayed-start task. A
typed candidate reproduces the complete stack layout, literals, state writes,
copy loop, return paths, and total size. Its only remaining mismatch is the
three signed-16 normalization destinations: the ROM normalizes the first two
arguments through r0 before saving them, while ordinary equivalent C lets
agbcc normalize directly into the saved registers and later inserts a move
before the immediate call. Signed/unsigned parameter variants, explicit
casts, old-style callee declarations, temporary aggregates, and arithmetic
normalization forms were tested. None yielded the target without artificial
compiler steering, so the raw body remains honestly classified until its
natural source lifetime is found.

## Palette sequence constructor and verified zero tail

The raw region at 0x080041E0 is one 136-byte constructor,
`CreatePaletteSequenceTask`; the apparent entry at 0x0800421E was an internal
address created by the old recursive disassembly. The function creates a
36-byte task state for `PaletteSequenceTask` at 0x08004268, normalizes a zero
frame count to one, allocates two `colorCount * sizeof(u16)` buffers, copies
the caller's two color arrays into them, and retains the output target. The
typed state in `src/palette_tasks.c` documents those owned buffers and the
signed halfword fields consumed by the callback.

The compiled instructions and literal pool end at 0x08004266. The original
two bytes at 0x08004266 are zero, whereas GNU `as` fills an implicit gap in an
executable section with the Thumb NOP bytes `C0 46`. A two-byte const data
object in the same placed section records the verified ROM bytes explicitly.
This is alignment data, not executable C or an optimizer hint, and the next
assembly section begins at its true callback boundary, 0x08004268. With that
tail represented, `make compare` reproduces SHA1
`5ed178bfbdf459867d64e5b91a9d9c72654e4051`.

## Five more raw-word functions recovered

A call-target scan found five functions whose entry bytes had no assembly
symbol because their bodies were still represented as raw words:

- `RuntimeSetBufferEEAName` at 0x08007604 copies the supplied name into the
  secondary runtime's +0xEEA buffer with `strcpy`.
- `CreateTaskB478` at 0x0800B478 creates a 256-byte main-manager task.
- `CreateTask1BAD8` at 0x0801BAD8 creates a 0x61C-byte task and stores its
  owner value at task offset 0x5E8.
- `CreateTask51E84` at 0x08051E84 creates a 0x7E8-byte task and stores its
  owner value at task offset 0x7A4.
- `CreateTask68C0C` at 0x08068C0C creates a 0xAD0-byte task and then resets
  the shared runtime state through `sub_0805615C`.

Straightforward typed calls to `CreateTask` reproduce all four constructors;
no allocator hint is needed. The callback meanings are not yet established,
so their constructors retain address suffixes rather than receiving invented
gameplay names. The source callers were also partly raw. Three BL pairs began
at addresses two bytes past a word boundary, so each encoded displacement was
split across adjacent `.4byte` directives. Those directives are now a
preserved leading halfword, a relocatable `bl` to the C symbol, and a
preserved trailing halfword. Two word-aligned calls were replaced directly.
The result removes 216 raw function bytes and five fixed call displacements;
`make compare` retains SHA1
`5ed178bfbdf459867d64e5b91a9d9c72654e4051`.

## Sprite-array cleanup and two task payloads recovered

Three more callable regions previously emitted as raw words now build from
clean C:

- `NcdReleaseSpriteArray` at 0x08053FD4 releases the allocations in eight
  consecutive 52-byte `NcdSprite` records.
- `CreateTask66068` at 0x08066068 creates a 0xC40-byte task state, retains its
  owner at payload offset 0xC30, and selects owner stage 12 or 28 from the
  owner's high flag bits.
- `CreateTask683C4` at 0x080683C4 creates a 0x238-byte task state, retains its
  owner at payload offset 0x218, sets owner stage 15, and caches the current
  encounter value at payload offset 0x21C.

The two constructor payloads are represented by structures rather than raw
task-relative stores. That structure recovery is also required for exact
code generation in `CreateTask683C4`: raw arithmetic causes agbcc to reuse the
allocation-size register, while `task + 1` followed by a typed field access
reproduces the ROM naturally. `CreateTask66068` has a verified two-byte zero
tail at 0x080660AE; representing it explicitly prevents GNU `as` from filling
the gap with a Thumb NOP. Five caller displacements are now relocatable named
branches. The manifest's five accidentally duplicated records were removed,
so coverage statistics once again count unique ROM ranges. `make compare`
retains SHA1 `5ed178bfbdf459867d64e5b91a9d9c72654e4051`.

## Task constructor reveals an IWRAM aggregate relationship

`CreateTask6EAFC` at 0x0806EAFC now replaces 72 bytes previously emitted as
raw words. It creates a 0xB24-byte main-manager task for `sub_0806EB44`, writes
mode 2 at offset 0x38B8 of the current game-state object, resets shared runtime
state through `sub_0805615C`, and returns the new task.

The target code keeps the address of `gMainTaskManager` live and adds 0xD18 to
reach the game-state root pointer. A verified partial IWRAM aggregate records
that relationship in C, replacing absolute-address arithmetic while leaving
the intervening bytes explicitly unknown. The apparent `sub_0806EB0C` entry
was inside this function and has been removed; the following callback begins
at the true 0x0806EB44 boundary. Its caller now uses a relocatable named `bl`.
`make compare` retains SHA1
`5ed178bfbdf459867d64e5b91a9d9c72654e4051`.

## VRAM and viewport reset remains raw

The callable region at 0x0805EE40 clears all 96 KiB of VRAM, clears the four
0xFC-byte KMP viewport records, resets two viewport words, initializes four
display-control halfwords, and enables three display flags through
`IwramSetFlags0810`.  This confirms that the region is code rather than an
opaque data block and that `KmpViewport` offsets 0x10 and 0x14 are 32-bit
fields.

A typed partial aggregate reproduced the behavior but made agbcc preserve
extra registers.  A named-offset version matched through all viewport clears,
then allocated the final display-control temporaries differently.  The ROM
reuses both an address offset and the value 0x1F43 through subtract-immediate
sequences; introducing C locals to express those relationships disturbed the
earlier allocation instead of reproducing the complete function.  The raw
region therefore remains authoritative until a natural, complete C shape is
found.  No partial reconstruction or register-forcing workaround was added.

## Random map-attribute position selector recovered

`GeneratedMapChooseAttributeIndex` at 0x08070F20 is now clean matching C. It
walks the current KMP's entire u16 attribute grid, records matching flat tile
indices in the generator's ten-entry scratch array, and returns an index
selected by `MapGenerationRandom`; no match returns -1. Two generator callers
now branch to the descriptive symbol instead of `sub_08070F20`.

The KMP header stores dimensions as unsigned layout values, while this routine
uses signed bounds checks. Casting both operands before each multiplication
reproduces the ROM's multiplication destination and signed branches. A result
local and explicit failure/done labels preserve the original success-first
block order. The former 96-byte assembly body and its false internal labels
are gone, including a verified two-byte zero tail at 0x08070F7E. The full ROM
comparison retains SHA1 `5ed178bfbdf459867d64e5b91a9d9c72654e4051`.

`GeneratedMapFindFreeRuntimeRoom` was refined alongside this work. Expressing
its real occupied/continue edge with labels gives agbcc the ROM's r4 loop
counter, r5 byte offset, and inline success block. Its only remaining
difference is one address operation: the ROM copies r5 to r1 and then adds r1
to the returned base, while ordinary C selects the equivalent two-register
`add r0, r5`. The candidate now uses the shared runtime-room structure and
documents that exact two-byte blocker; it remains nonmatching rather than
accepting a register constraint or artificial operation.

## Battle dispatch fallback recovered

The 20-byte function at 0x08015268 is now matching C as
`BattleActionUnavailable`. It is the repeated fallback in 44 entries of the
444-entry `gBattleActionHandlers` table. The handler ignores the first three
dispatch arguments, changes a nonzero status word to -1, preserves zero, and
returns zero.

The old table used an absolute odd-address alias (`sub_08015269`) to preserve
the THUMB bit. Every fallback entry now references the C function symbol, so
the linker supplies the THUMB function-pointer bit and can relocate the
handler. The raw assembly body and obsolete absolute alias were removed.
`make compare` retains the expected SHA1.

Two larger raw-code candidates were decoded while selecting this function.
The region at 0x08056578 compacts the nonzero entries of the game-state
halfword table at +0x2E58 into a zero-filled 444-entry stack buffer before
copying it back. Its two loops use the engine's 16.16 induction form, but the
current clean reconstruction assigns the loop pointers and step to different
registers, so it remains raw. The no-argument routine at 0x0806DEC0 clears
VRAM and four `KmpViewport` records, resets their +0x10/+0x14 fields and the
display-control state, loads `ST_BG11.KMP`, and renders viewport zero. A typed
version reproduces the calls and writes but changes saved-register allocation
when its repeated offsets are expressed cleanly; it also remains raw rather
than accepting a register constraint.

## Game-state flag setter recovered

The 36-byte region at 0x08006760 is now clean matching C as
`GameStateSetFlagsAC`. It enables or disables one bit in the game state's
+0xAC flag bank through `BitSet`; the adjacent `GameStateTestFlagsAC` reads
the same bank. The script-native setter and field-runtime caller now use the
relocatable name instead of `sub_08006760`.

This function also confirms a useful natural agbcc source pattern. Loading
`gIwramBase` and the linker-defined game-state-root offset into separate local
variables before dereferencing the root reproduces the ROM's literal order
and argument shuffle. The match needs no register declaration, inline
assembly, volatile access, or fixed address.

## Runtime-status-aware game-state setter recovered

The 40-byte function at 0x08006F0C is now matching C as
`GameStateSetField425A`. Before storing the signed-byte field at game-state
offset +0x425A, it clears the paired runtime status bytes at +0xEE8 and
+0xEE9 through `ClearRuntimeStatusBytes`. All eight known callers now use the
relocatable function name.

Like the +0xAC flag setter, this function naturally matches when the IWRAM
base, linker-defined root offset, and dereferenced game-state pointer are
expressed as separate locals. Keeping the status reset as its real helper
call also preserves the original saved value across that call. No register
pin, inline assembly, fixed address, or dead compiler-shaping code is needed.

## Paired game-state field setter recovered

The 48-byte region at 0x08006DF0 is now matching C as
`GameStateSetField424C50`. It stores the paired 32-bit values at game-state
offsets +0x424C and +0x4250. All 68 known callers now branch to its
relocatable symbol.

The target reloads the game-state root before the second store. A typed
partial IWRAM layout and a typed partial game-state layout express the real
alias relationship: the pointed-to game state could overlap the IWRAM root
slot, so the first store can invalidate that slot. agbcc then emits the reload
naturally. This exact match replaces a pattern that could otherwise be
mistaken for a need for volatile access or register pinning.

## Five-part runtime update wrapper recovered

The 32-byte function at 0x08009A04 is now matching C as
`RuntimeUpdateFiveParts`. It calls the shared per-part updater for part
indices zero through four while preserving the actor and group arguments.
All eight known callers use the relocatable name.

The function body matched directly as an ordinary bounded loop. The original
two zero alignment bytes required an explicit source-level tail object because
the assembler otherwise selected its THUMB NOP fill. The raw successor at
0x08009A24 also required its own section boundary after the wrapper was
removed from the assembly source; the first full-ROM comparison caught both
layout details before the change was accepted.

## Secondary-runtime mode setter recovered

The 44-byte region at 0x0800AFA0 is now matching C as
`RuntimeSetModeE4B`. It always stores the requested mode in secondary-runtime
byte +0xE4B; mode zero also clears the adjacent +0xE4C state byte. All six
known callers now use the relocatable name.

Keeping `&gSecondaryRuntime` as a local pointer-to-pointer naturally preserves
the global slot across both stores and reproduces the ROM's reload. The old
`sub_0800AFC2` label was not a function at all: it split the upper halfword of
the `0x03004020` global-address literal and is removed with the raw body. The
result uses ordinary C without fixed addresses, register pins, inline
assembly, volatile access, or dead code.

## Field-actor mode dispatcher recovered

The 36-byte function at 0x08017E4C is now matching C as
`FieldActorUpdateForMode`. It chooses the dedicated mode-1 actor handler when
game-state field +0x4254 equals one; all other modes use the general handler
with arguments 3 and 4. Both known callers now use its relocatable name.

Decoding the formerly literal branch at 0x08017E50 proved that its target is
the existing `GameStateGetField4254` accessor. The wrapper then matched as a
direct C conditional. The raw successor begins at 0x08017E70 and now has an
explicit section boundary, preventing its bytes from being absorbed into the
new C section.


## Three-group runtime update wrapper recovered

The 24-byte function at 0x08075EBC is now matching C as
`RuntimeUpdateFirstThreeGroups`. It applies `RuntimeUpdateFiveParts` to actor
zero for runtime groups zero through two. The bounded loop compiles directly
to the original instruction stream and uses no compiler hints or fixed ROM
addresses.

This extraction also confirms that the word run beginning at 0x08075ED4 is
code, not a literal pool or padding: it starts with a high-register function
prologue and continues as the previously audited hidden function in that
region. Its raw bytes remain intact in a new explicit section so removing the
wrapper cannot slide or relabel that code.

## Hit-bounds translation recovered

The 40-byte function at 0x08006C2C is now matching C as
`HitBoundsTranslate`. It translates all four signed corner offsets in a
`HitBounds` record by a world-space x/y position. Its sole raw caller now uses
the relocatable name.

The ROM canonicalizes both incoming coordinates to signed 16-bit values before
reading any bound. Explicit signed locals reproduce that ABI behavior. The
first two source fields share a temporary, while the final bottom coordinate
updates the y local. For the top coordinate, `translatedY - -top` is a
well-defined signed addition over the field's proven range and prevents agbcc
from commuting the otherwise equivalent operands. This recovers the exact
THUMB encoding without a register constraint, inline assembly, volatile
access, dead code, or a fixed address.


## CRT-fade natives, runtime value lookup, and sprite hit bounds recovered

Four functions totaling 140 bytes now build from matching C:
`ScriptNativeSetCrtFade` (0x08005C38, 36 bytes),
`ScriptNativeGetCrtFade` (0x08005C5C, 24 bytes),
`RuntimeGetPartValue` (0x08009AF8, 44 bytes), and
`ScriptSpriteSetHitBounds` (0x08011414, 36 bytes). Their raw callers and
function-table entries now use relocatable symbols.

The scene-native registration table provided stronger names than control-flow
inspection alone: entries `SetCrtFade` and `GetCrtFade` point at 0x08005C39 and
0x08005C5D. The second address had been emitted as six anonymous words after
the first handler; disassembly proves it is a complete leaf that stores its
argument in IWRAM +0x3AF8 and returns script status 1. That IWRAM offset is now
a named linker symbol. Its natural literal-pool alignment already supplies the
ROM's two zero bytes; adding a separate tail object grew the section by four
bytes and was correctly rejected by the link-size check.

The native name `SprHitRect` confirms that script-sprite record offsets
0x1C..0x22 are a `HitBounds` structure and byte-0 bit 7 enables those bounds.
The final record word at +0x24 is also now represented as the auxiliary pointer
already allocated and released by the sprite lifecycle. The worker stores four
truncated halfwords and enables the flag exactly as the ROM does.

`RuntimeGetPartValue` indexes a signed-halfword table at secondary-runtime
offset `actor * 1672 + group * 104 + 0x658`. Reusing a single `offset` local is
load-bearing but still ordinary C: it keeps the incoming element index in r2
and the long-lived runtime base in r4, naturally matching the original.

The adjacent table-base helper at 0x080099E0 was also reconstructed
semantically, using both the typed layout shared by
`RuntimeGetActorPartRecord` and direct/reused offset forms. All versions had
identical behavior but allocated the actor, group, and base pseudos differently
from the ROM. Its raw body was restored after testing; no register pin, inline
assembly, volatile qualifier, or optimizer fence was accepted merely to force
a match.


## Secondary-runtime list-slot reset recovered

The 44-byte function at 0x08008A44 is now matching C as
`RuntimeResetListSlot`. Each slot owns a 12-byte intrusive list at secondary
runtime +0x80 and a corresponding owner pointer at +0xB0. The function
initializes the selected list through the already named `ListInit`, reloads the
runtime root after that call, and clears the owner pointer. All nine raw callers
now use its relocatable symbol.

Keeping the address of `gSecondaryRuntime` and the slot in locals naturally
preserves them in callee-saved registers across `ListInit`; the resulting C
matches without fixed addresses, register pins, inline assembly, volatile
access, or dead code.

## Runtime-list sprite-allocation release recovered

The 48-byte function at 0x08008BE4 is now matching C as
`RuntimeReleaseListSpriteAllocations`. It walks the selected intrusive list at
secondary-runtime +0x80 and releases the NCD allocation embedded immediately
after each node's two link pointers. Callers reset the list separately with
`RuntimeResetListSlot`; this function deliberately leaves the links intact
while traversing them. All five known callers now use its relocatable symbol.

An explicit `listOffset` local preserves the original calculation order: agbcc
loads the runtime root, forms `slot * 12`, adds the list-table base, and then
adds the slot offset. The typed `List`/`ListNode` and `NcdSprite` views produce
the exact instruction stream without a register pin, inline assembly,
volatile access, dead code, or a fixed address.

## Host-test section garbage collection and ScriptSprite ABI

Host tests that compile a production source file directly now use
`-ffunction-sections -fdata-sections` and link with `--gc-sections`. This keeps
the selected production functions and their dependencies while preventing
unrelated functions in the same translation unit from imposing ROM-only
link dependencies. It fixes the item and map-field CI links after source-file
consolidation without adding test-only stubs for behavior those tests do not
exercise.

`ScriptSprite::auxiliary` is stored as a 32-bit GBA address rather than a host
pointer. That preserves the verified 40-byte record size on 64-bit test hosts,
so `ScriptSprite` array traversal has the same stride as the GBA. Tests also
use the decoded `hitBoundsEnabled` name for byte-0 bit 7.

## Game-state flag subsystem organized

Nine already matching packed-flag functions are now grouped in `src/flags.c`
with their public declarations and bank layout in `include/flags.h`. The
script-visible game flags at +0xAC, 10,000 background-attribute flags at
+0x12C, deck ownership flags at +0x26F8, and the still-unresolved bank at
+0x2730 are no longer scattered across general runtime accessor files. Deck
callers use the shared offset constant instead of repeating `0x26F8`.

Moving these functions does not alter placement: every body retains its
address-specific `AT()` section, and the complete ROM remains byte-identical.
The +0x2730 API deliberately keeps an offset-based name until gameplay
evidence establishes its role; contributor guidance is in
`docs/game-flags.md`.

## Point distance and angle helpers recovered

The adjacent helpers at 0x080020EC and 0x08002118 now compile from clean C as
`CalculatePointDistance` and `CalculatePointAngle`. Both accept two signed
16-bit points. Distance forms 32-bit deltas and returns the low 16 bits of the
BIOS integer square root of `dx * dx + dy * dy`; angle narrows each delta back
to signed 16 bits before calling BIOS `ArcTan2` and returns its signed 16-bit
result. Two raw definitions and fifteen call references were replaced with
the relocatable names.

Explicit x/y locals make agbcc perform the four ABI sign extensions in argument
order. Passing the two narrowed angle expressions directly to `ArcTan2` keeps
each subtract-and-narrow sequence together, matching the ROM without a
register pin or evaluation-order trick. The angle section includes its verified
two-byte zero tail so assembler alignment cannot substitute a THUMB NOP.

## Link packet inactive-record selector

`RuntimeBuildInactiveRecordPacket` (0x08004FC4) now compiles byte-identically
from ordinary C. The fixed IWRAM root at 0x0300401C is named `gRuntimeState`;
its selector at +0x1AC chooses between the two adjacent 24-byte records at
+0x14C and +0x164. This function deliberately submits the record that is not
currently selected to `LinkBuildSendPacket`, rather than returning the current
record as `RuntimeGetCurrentRecord14C` does.

Tracing `LinkBuildSendPacket` (0x080049F4) established its complete behavior:
it writes the link sequence and XOR peer identifier into a four-byte header,
zeros the checksum, copies six 32-bit words of payload with BIOS `CpuSet`, sums
all 14 halfwords of the resulting 28-byte packet, stores the one's-complement
checksum minus 16, and raises the send-ready byte. The raw function has been
renamed accordingly. Several natural struct-based C forms reproduced the same
88-byte control flow but assigned the persistent IWRAM-root address and checksum
to r5/r4 instead of the ROM's r4/r5, and assigned the loop counter to r2 instead
of r3. Forms that kept the root implicit introduced redundant reloads and grew
to 92 or 96 bytes. Because register pins and inline assembly are forbidden by
`PRET_STANDARDS.md`, the packet builder remains named assembly until surrounding
link-runtime types or code expose a natural source shape that matches.

**Resolved (2026-11-27):** the missing type was the SDK `MultiSioPacket`;
the routine now matches as `MultiSioSendDataSet`. See "MultiSio link library"
below.

## Link-transfer record reset routines

The raw range at 0x08004F10..0x08004F94 contains two functions, not the two
starts implied by the old assembly labels. `RuntimeClearTransferRecords`
(0x08004F10, 84 bytes) clears the two 24-byte receive records at +0x17C and
+0x194, then the two send records at +0x14C and +0x164.
`RuntimeClearSendRecords` actually begins at 0x08004F64 and clears only the send
pair. The former `sub_08004F70` label pointed twelve bytes into that second
function because its prologue and first address calculation had been emitted
as three `.4byte` values. Re-disassembling bytes from `baserom.gba` exposed the
real boundary.

Both functions now compile byte-identically as ordinary C. The four-record
reset uses the ROM's 16.16 induction value: it starts at `1 << 16`, preserves
the current value for the signed high-half comparison, advances the destination
by one 24-byte record, and stops after two iterations. This is the verified
fixed-point loop form documented in `AGBCC_CODEGEN.md`; no register hints or
inline assembly are involved. For `RuntimeClearSendRecords`, agbcc emits the
required two-byte zero alignment before the literal pool itself; adding an
explicit tail would grow the section by four bytes and fail the linker size
assertion.

## Hidden selected group-record accessor

`RuntimeGetSelectedGroupRecord` begins at 0x0800500C, six bytes before the old
`sub_08005012` label. Those six bytes narrow the argument to its low signed
16 bits and scale it by the runtime group's 0x100-byte stride; they had been
misclassified as one `.4byte` and two `.byte` data directives. The function
reads the signed selector at group offset +0x2AA and returns the corresponding
24-byte record from the table at group offset +0x1B0.

The exact, shiftable C keeps the two narrowing shifts as separate statements
and assigns `&gRuntimeState` between them. That source order reproduces the
ROM's `lsls; ldr; asrs` schedule, while named stride and field constants make
the otherwise unusual operation explicit. Building the record-base pointer
before the selector address also preserves the ROM's r2/r1 arithmetic order.
No caller was found among direct THUMB `bl` instructions, so the neutral name
describes only the verified layout and selection behavior.

## Guarded field-actor state update

`FieldActorTryRunStateUpdate` (0x08017BA8, 48 bytes) now compiles
byte-identically from typed C. It returns false when the actor's signed byte at
+0x27A is nonzero or the action state's signed byte at +10 is zero. Otherwise
it calls the existing state worker at 0x08017BD8 with both original pointers
and returns true. Both direct callers are branches of the surrounding field
actor update routine at 0x08017ABC. The exact source needs no hint: preserving
an actor pointer local, initializing the result before the guards, and using
the signed byte types naturally reproduce the ROM's r2/r3 and `ldrsb` layout.
The action's higher-level meaning remains unproven, so the function and fields
use neutral state/update terminology.

## Actor byte accessors and hexadecimal digit helper

Five functions totaling 152 bytes now compile byte-identically from ordinary
C. `RuntimeActorGetField234`, `RuntimeActorSetField234`,
`RuntimeActorGetField34C`, and `RuntimeActorSetField34C` cover two signed-byte
fields in each 1672-byte secondary-runtime actor record. The +0x34C getter at
0x08009478 had no symbol at all: its complete 32-byte body was previously
stored as eight anonymous `.4byte` values between the two setters. All known
raw callers now use the relocatable accessor names.

The matching source takes the address of the `gSecondaryRuntime` pointer slot
before scaling the actor index, then reuses the index as the running address.
This gives the original load order and explains the +0x234 getter's
`ldrb`-plus-sign-extension sequence without register pinning. The previously
documented idea that this sequence indicated a different compiler path was
incorrect; it is an ordinary lifetime-dependent agbcc choice.

`EncodeHexDigitFromS16` at 0x080577A0 converts one signed-halfword digit to an
uppercase hexadecimal character. Keeping the input and branch result as two
locals prevents agbcc from folding the branches into a base addition plus
seven, reproducing the ROM's separate `'0'` and `'A' - 10` paths. These five
functions use named globals and offsets, contain no inline assembly or forced
registers, pass `make compare`, and do not add any PRET audit violations.


## Battle-party record helpers (2026-09-20)

Five functions totaling 228 bytes now compile byte-identically from ordinary C:

| Address | Bytes | Function | Recovered behavior |
| --- | ---: | --- | --- |
| 08055EC8 | 56 | `BattlePartyFindDefaultIndex` | Find a signed ID in `gBattlePartyDefaults`, returning `-1` when absent. |
| 08055F00 | 56 | `GameStateHasField3880Value22` | Test the eight runtime IDs at state offset `0x3880` for ID 22. |
| 08055F38 | 20 | `BattlePartyGetDefaultId` | Read one signed ID from `gBattlePartyDefaults`. |
| 08055F88 | 48 | `GameStateRecordSetField2` | Set record field 2 and clamp it to signed field 4. |
| 08055FB8 | 48 | `GameStateRecordAddField2` | Add to record field 2 and clamp it to signed field 4. |

The getter at 08055F38 had no symbol in the old split. Its complete body was
stored as raw words after the preceding function's epilogue. Re-disassembling
the base ROM established the true start at 08055F38 and the next function at
08055F4C. It has no direct call site, so its name describes only the verified
table operation.

The two field-2 routines use a separate `u16` stored value. This expresses the
observed truncation before the signed comparison and makes agbcc emit the
ROM's explicit zero-extension and sign-extension without a register request.
The same lifetime also keeps the record pointer in r1 and the unsigned limit
in r2, resolving the earlier near match for 08055FB8. Both functions use named
field offsets and relocatable calls.

`sub_08055F4C`, the 84-byte-record resolver, remains in assembly. Its clean C
candidate has the correct behavior, size, literals, and control flow, but agbcc
keeps the returned index in r2 and the root slot in r1 while the ROM uses r1
and r2 respectively. No register pin, inline assembly, fake volatile access,
or compiler switch was accepted to force the match.

## Consumable inventory copy counter (2026-09-20)

ROM 0x08057078..0x080570BC is identified as
`CountConsumableInventoryCopies`, a scan of all 256 signed-halfword slots at
game-state offset `0x31D0`. The routine maintains one fixed-point counter for
the slot walk and another that advances only when the requested ID is present;
the latter is the returned number of copies. Its three callers branch to the
descriptive relocatable assembly symbol.

The ROM forms the first slot address by loading the game-state pointer and
adding `0x31D0`, then advances that pointer by two bytes. Natural pointer C
reproduces the behavior and structure but swaps the registers holding the base
and offset. A pointer/`u32` union could make agbcc emit identical bytes, but it
served only to steer those registers and was rejected under the PRET rule.
The clean candidate is retained in `src/nonmatching/consumable_inventory.c`;
the matching implementation remains assembly until its natural source shape
is recovered.

This trace corrected an earlier classification: `0x31D0` is the consumable
inventory, while `0x33D0` is its 512-byte snapshot. The getters, slot clearer,
and snapshot pair were renamed accordingly. Clean candidates for the adjacent
insert and remove-by-ID functions at 0x080570BC and 0x080571A0 reproduce the
logic but not the ROM's register allocation, so both remain in assembly under
the PRET fallback rule.

The native table supplies one more independent confirmation: command 109 is
named `ItemInit` and points at 0x08012D64, which clears all 256 halfwords at
`0x31D0`. Its C symbol is therefore `ScriptNativeClearConsumableInventory`;
the earlier map-oriented name and comment were incorrect.

## Script engine strings and command registry (2026-09-20)

The apparent instructions at ROM 0x08086A14..0x08086B58 were a 324-byte pool
of NFP archive names, resource names, filename extensions, and script-engine
command names. The adjacent registry at 0x081ACB7C..0x081ACC44 is a typed array
of 24 `{ name, THUMB handler }` entries followed by a null terminator. All 24
handlers were already matching C functions. Both regions now compile from
named C objects in `src/script_opcode_table.c`; callers use the relocatable
`gScriptEngineFunctions` symbol, and the obsolete fixed aliases are gone.

The 12-byte zero default record at 0x081AC698 and four-byte decimal format at
0x081AC6A4 are also C data. Together these changes move 540 confirmed data
bytes out of disassembly while preserving every byte of the Japanese ROM.
They also improve the matching-source shiftability lower bound from 1,227 to
1,336 manifest ranges.

The audit found further likely arrays that remain in assembly pending complete
ownership and layout evidence: the script chunk/tag pool at
0x081AC650..0x081AC698 and the resource-name pool beginning at 0x080880C0.
Some pointers from surrounding runtime tables address their interiors, so
those ranges must be converted as complete owned structures rather than
deleted as isolated strings. Jump tables and literal pools remain attached to
their owning functions and are not counted as standalone data arrays.

## Halfword resource natives (2026-09-20)

`ScriptNativeQueryModeResource` (0x08012DB4) and
`ScriptNativeSetModeResource` (0x08012DF8) now match without their three
register constraints. Their ROM instructions preserve `r1` and load arguments
with `ldrsh [r1]`; declaring the parameter as `const s16 *` expresses that ABI
directly instead of introducing a casted alias. Using the named numeric
`GAME_STATE_ROOT_IWRAM_OFFSET` for the separately loaded IWRAM offset makes
agbcc naturally use `r2` for the offset while `r1` remains live. This explains
both formerly forced allocations and retains shiftable named layout data.

The tempting subtraction-of-a-negated-offset expression also selected the
desired registers, but it modeled no real subtraction and was rejected. The
verified parameter and layout types provide the ordinary C shape instead.

## Friend ARM slot lifetimes (2026-09-20)

`ScriptNativeSetFriendArms` (0x08012B98) computes a friend-record slot once to
store an ID and again to read that ID for the default-definition lookup. These
are separate pointer values rather than one pointer carried across the call
boundary. Expressing each calculation with a block-scoped `u8 *slot` gives
agbcc the original non-overlapping lifetimes and reproduces all 55 ROM
instructions without the former r0 register constraint. This removes the last
PRET hard errors from `src/resource_native.c` while keeping the ROM byte exact.

## Sound fade constructor recovered (2026-09-21)

`CreateSoundFadeTask` at 0x080056AC now compiles from ordinary C and replaces
all 116 original bytes. The ROM passes `SoundFadeTask` to `CreateTask`, then
invokes the same callback after initializing the task. Assigning the typed
callback in `CreateTask`'s second argument exposes both uses while preserving
the ROM's evaluation order: agbcc loads the manager into r0, the callback into
r1, moves the callback to sl while r1 stages the 16-byte payload size, and
later emits `_call_via_sl`. That compiler helper is an alias at the existing
`bx r10` veneer at 0x08080BE8. The former nonmatching candidate and duplicate
assembly body are gone; the source uses no register constraint, inline
assembly, volatile dependency, or integerized pointer. `make compare` confirms
the complete Japanese ROM remains byte-identical.

## Sound idle-wait constructor fallback (2026-09-20)

`CreateSoundPlayerIdleWait` at 0x08005848 selects one of nine sound players,
returns an immediate activity result when requested, or creates a 12-byte
script-visible wait task. Its switch table, default-player path, signed status
test, task initialization, pending-count update, and return behavior are all
reconstructed in readable C.

The matching C formerly forced three registers. Individual removal proved
that the status-only candidate differs in four r0/r1 instructions, while the
wait and callback candidates change allocation across the prologue and task
path without changing the 216-byte size. Parameter reuse and earlier callback
initialization produced different lifetimes and moved the jump-table layout.
Calling a typed callback local after task creation now explains the third saved
value and the ROM's `bx r5` veneer, but agbcc assigns the callback to r4 and the
returned task to r5 rather than the ROM's r5/r4 allocation.
The exact implementation is therefore retained as named, relocatable assembly
in `asm/code/code_0000C0.s`, and the clean candidate is kept in
`src/nonmatching/sound_idle_wait.c` for later reconstruction.

## Save-write forwarding wrapper fallback (2026-09-20)

`CreateSaveWriteTask` at 0x0806E4BC is a three-argument adapter for
`CreateSaveTask(0, save, size, completion)`. Its direct callers at 0x0806E32A
and 0x0806E408 independently prove that `save`, `size`, and `completion` arrive
in r0, r1, and r2, so swapping the prototype to influence allocation would be
incorrect.

The ROM preserves `save` in r5 and `size` in r4; ordinary locals, reversed
declaration and assignment orders, plain `register` storage, and both compiler
binaries preserve them in the opposite registers. The old source forced r4
and r3. The exact 24-byte adapter now lives as relocatable assembly in
`asm/code/code_0680C0.s`, while its clean wrapper is retained in
`src/nonmatching/create_save_write_task.c`. All other recovered save routines
remain matching C.

## Map halfword-copy native fallback (2026-09-20)

`ScriptNativeCopyMapHalfwords` at 0x08012D04 clears the game-state halfword
record at offset 0x426A, clamps the VM argument count to 40, and copies each
32-bit argument into the record as a narrowed halfword. Its natural typed loop
retains the volatile root-slot reload and reproduces the ROM's 72-byte size,
control flow, literal pool, and memory operations.

Both available agbcc snapshots nevertheless order one address calculation
differently and choose a different operand lifetime for the fixed-point loop
update. The former linked C forced r2 and r1 to conceal those differences. The
exact body now lives as named, relocatable assembly in
`asm/code/code_0100C0.s`, and the readable candidate remains in
`src/nonmatching/script_native_copy_map_halfwords.c`. This removes all four
PRET hard findings from `mapping.c` without claiming that the original source
used register constraints.

## SRAM cartridge-library fallback (2026-09-20)

`ReadSram`, `WriteSram`, and `VerifySram` at 0x08079EDC..0x08079FA8 are
self-contained byte-transfer entry points that configure the cartridge bus's
SRAM wait state before accessing save memory. Natural volatile C recovers the
loop structure, including the r3 remaining-byte lifetime, but both available
agbcc snapshots swap the WAITCNT value and mask registers relative to the ROM.
Direct register read-modify-write forms produce the same difference.

Their exact implementations are therefore named assembly in
`asm/code/code_0780C0.s`, while readable versions remain in
`src/nonmatching/sram_access.c`. `include/gba/io_reg.h` now defines
`REG_WAITCNT`, keeping the physical GBA register address in the hardware layer.
`WriteSramFast` remains matching C. The change removes eight PRET hard findings
without attributing r0/r2 constraints to the original source.

## Affine-slot search fallback (2026-09-20)

`SpriteAffineFind` at 0x0807CC18 performs a 32-entry wraparound search over
occupied affine slots and updates the next-search cursor on success. The ROM
keeps the mutable sprite-engine root address in r8 and rematerializes the unit
bit used by `1 << slot` inside the loop. Natural agbcc C instead retains the
unit in r8, moves the root to r9, and expands the saved-register frame from one
high register to two.

Direct and named mask expressions, plain `register`, earlier root lifetimes,
single-root forms, and both compiler frontends were tested. None matched
without specifying machine registers. The exact 106-byte routine and its
two-byte tail are now named assembly in `asm/code/code_0780C0.s`; the clean
typed search is retained in `src/nonmatching/sprite_affine_find.c`. This
removes all six findings from the former matching source.

## Interpolation work-buffer initialization (2026-09-20)

`SpriteInterpolationInit()` (0x0807DB54) assigns eight `s32` work arrays in a
caller-owned buffer, with one unused word between consecutive arrays, and
widens the initial X/Y coordinate pairs from `s16`. The prior matching C forced
four registers and used an empty assembly fence; it also read an uninitialized
pointer solely to influence allocation.

Clean typed C preserves the algorithm, size, branches, and stores but rotates
the storage, count, and Y-output registers. Reloading the Y pointer through the
state structure corrects one member of that cycle, while all 120 declaration
orders for the relevant locals fail to correct the remaining pair. Both agbcc
frontends and several layout and assignment spellings were also checked. The
exact 94-byte routine plus its two-byte tail therefore remains named assembly,
and `src/nonmatching/sprite_interpolation_init.c` holds the well-defined C
reference for later source-shape work.

## Sprite projection state and register allocation (2026-09-20)

The sprite-state values at offsets 0x144..0x14B are now identified as a signed
projection divisor followed by signed X/Y viewport origins. They are used by
`SpriteProjectPoint`, `SpriteEngineSetProjectionDivisor`,
`SpriteEngineGetProjectionDivisor`, `SpriteSetViewportOrigin`, and the
corresponding origin getter. Earlier `SetAffineWork`/`GetAffineWork` names were
incorrect pointer-based guesses and have been replaced with the verified
numeric role.

The prior projection reconstruction forced its running origin into r4.
Removing that constraint preserves the 104-byte function size but rotates six
saved-register values. A direct typed formulation is 96 bytes, and exhaustive
testing of all 720 declaration orders with the observed assignment order found
no exact prologue. The exact function remains named assembly; its typed C
reference is `src/nonmatching/sprite_project_point.c`.

## Fixed-point vector rotations (2026-09-20)

The renderer's three axis rotations use a 4096-step turn and 18.14 sine-table
values. Their readable formulas are now collected in
`src/nonmatching/sprite_vector_rotate.c`, with named angle-mask, quarter-turn,
and fractional-bit constants. The exact ROM forms reload sine and cosine for
the second output rather than retaining the first pair.

The old matching C forced each table value into r3. Clean agbcc instead retains
the second input component in r6 and loads table values through r7. Both
compiler snapshots, typed indexing, a possible fourth parameter, explicit
scratch flow, and 2,000 declaration orders were tested without recovering the
ROM's r3/sl lifetime. The exact routines are now named assembly in
`asm/code/code_0780C0.s` rather than C with an unexplained register request.

## Affine coordinate packing and matrix construction (2026-09-20)

The first eight bytes of `SpriteAffineTransform` encode two signed 28-bit
coordinates. X bits 0..15 use the first halfword; X bits 16..27 and Y bits 0..3
share the second; Y bits 4..27 use the low 24 bits of the following word. The
top byte of that word is preserved for attributes. The fields are now named
`packedXLow`, `packedXHighAndYLow`, and `packedYHighAndFlags` accordingly.

The previous packing and matrix routines used eleven forced registers and two
empty barriers. Removing the hints yields 140/116 bytes with new agbcc and
144/120 with old agbcc, compared with 152/124 bytes in the ROM. Their clean
fixed-point algorithms and named masks remain in
`src/nonmatching/sprite_affine_transform.c`; exact named assembly replaces the
obsolete hint-bearing translation unit.

## Script resource insertion (2026-09-20)

`ScriptResourceSet` at 0x0807E9F4 now compiles from clean typed C. The VM
context contains a general allocation heap at offset 0, a resource-node heap
at offset 4, and the 587-entry resource bucket array pointer at offset 8; all
three are now named fields. Keeping `&gScriptBytecodeRoot` in an ordinary
pointer-to-pointer local models the global slot that the routine rereads after
calling `strcpy`.

The previous byte-matching experiment converted the bucket pointer to `u32`
to exchange two compiler registers. That cast was rejected as steering.
Writing the linked-list read and write as two direct typed subscripts gives
agbcc the original r1 bucket-base/r0 scaled-index allocation naturally. The
152-byte assembly body and its nonmatching candidate were removed after the
full ROM remained byte-identical.

The following 320 bytes at 0x0807EB18..0x0807EC58 are the same hash-table
operations with an explicit heap and bucket array. They now compile as
`ScriptResourceTableFind`, `ScriptResourceTableSet`, and
`ScriptResourceTableRemove`. Existing registration callers establish the
six-argument insertion ABI and use the shared node type directly. All three
matched from ordinary linked-list traversal and typed bucket indexing on the
first compile; their raw assembly bodies and placeholder names were removed.

## Script execution-state initialization (2026-09-20)

`ScriptExecutionStateInitialize` at 0x0807EEC4 now compiles from clean C. It
creates the general heap, accepts or allocates the 587-entry named-resource
bucket array, registers built-in resources when it owns that array, clears two
32-entry resource-slot banks, and initializes the script result/name records.

This identifies the complete 0x234-byte execution-state layout through offset
0x22C: two heaps, resource buckets, current frame, two resource counts, two
resource-slot banks, the step budget and dispatch fields, pending-task state,
and the two pointer records. Direct typed access through the mutable global
root preserves the ROM's reloads around calls and gives the exact 204-byte
function without compiler steering. The word at 0x0807EF90 is a separate
no-op leaf and remains at its original address in assembly.

## Script execution-state reset (2026-09-20)

`ScriptResetExecutionState` at 0x0807F0EC is now clean matching C. It unwinds
the active frame chain, releases each newly exposed frame's temporary pools,
resets every live slot in both named-resource classes, and changes the
per-slice dispatch budget to 64. This also confirms that the halfwords at
execution-state offsets 0x10 and 0x12 are the live counts for the first and
second named-resource slot banks; their accessors now carry those names.

## Dialogue runtime initialization (2026-09-20)

`InitializeDialogueRuntime` at 0x08008358 initializes the shared dialogue and
window state at IWRAM 0x03000810. It first clears the associated buffer table,
sets the four tile and map allocation boundaries, installs the default flag
word, enables modes 0 and 1, disables modes 2 and 3, clears the active-window
field at offset 0x1C, and loads the default window graphics.

The recovered `DialogueRuntimeConfig` names the fields proved by those stores.
Bytes 0x0A..0x1B remain unknown and deliberately retain an offset-based name
until their readers establish the layout. The fixed IWRAM location is exposed
through the named `gIwramField0810` symbol rather than repeated as a raw address
in C.

## Actor-part paired field setter (2026-09-20)

`RuntimePartSetFields653And654` at 0x08009C08 writes one signed-state byte at
per-part offset 0x653 and the adjacent halfword at 0x654. Its two callers use
the pair to enable or disable the adjustment interpreted by the following
routine at 0x08009C40. The expanded typed address calculation confirms this is
the same 104-byte-stride actor/part table used by the neighboring 0x651,
0x652, and 0x656 accessors. It compiles to all 56 original bytes without
register hints, integerized pointers, or volatile access.

The adjacent `RuntimePartApplyField654Percentage` at 0x08009C40 reads that
pair. A clear state byte returns the caller's value unchanged; a set byte
returns `(percentage * value) / 100 + 1`. The source uses an explicit enabled
path because the ROM places the disabled return before the function's literal
pool and the percentage calculation after it. That ordinary control flow
reproduces all 84 bytes exactly and gives five callers a descriptive symbol.

## Secondary object hit-box copy (2026-09-20)

`RuntimeObjectCopySecondaryHitBounds` at 0x0800A724 resolves an object table
entry's signed character ID, selects `bounds[1]` from its typed
`BattleCharacterDefinition`, and copies the four signed edges to caller-owned
storage. It is the secondary-box counterpart to the neighboring primary-box
routine at 0x0800A6EC. Direct structure members reproduce the ROM's four
halfword loads and stores across all 56 bytes, replacing thirteen raw assembly
call sites with a descriptive symbol.

## Primary object hit-box copy (2026-09-20)

`RuntimeObjectCopyPrimaryHitBounds` at 0x0800A6EC performs the same typed
object and character-definition lookup as the secondary-box routine, then
copies `bounds[0]` into caller-owned storage. Keeping the primary and
secondary paths adjacent in `runtime_objects.c` exposes the two-entry use of
the character definition's bounds array and replaces three raw assembly calls
with the corresponding descriptive symbol.

### Deferred neighboring lookup

**Stale, corrected later the same session**: the paragraph below described
the 0x08011464 hit-region lookup as remaining in assembly. It has since
matched: `GameStateGetHitRegion` in `src/hit_region.c`, read through the
`IwramGameStateRootLayout` struct-root technique documented elsewhere in
this file. See `src/decompiled.json` for the current entry. Original text,
kept for the register-coalescing detail in case a similar case recurs: "The
0x08011464 hit-region lookup remains in assembly. Several direct typed
forms correctly index `struct HitRegion`, but agbcc coalesces the result
into `r0`; the ROM keeps the address in `r1` until its final move to `r0`.
No typed source shape tested so far reproduces that lifetime naturally, so
the routine was left intact instead of adding register or expression-order
steering."

## Actor-part value counting (2026-09-20)

`GameStateCountActorPartValue` at 0x0800997C retrieves the twenty signed
halfwords for an actor/part pair and counts entries equal to the requested
value. Its only caller compares this count with the corresponding five-entry
runtime count while choosing replacement values. A descending `for` loop and
typed `s16 *` walk reproduce the ROM directly, including its signed argument
truncation and two-byte alignment tail.

## Map halfword-record accessor (2026-09-20)

`GameStateGetMapHalfwordRecord` at 0x0805753C returns the shared 0x50-byte record at
game-state offset 0x426A. The map renderer indexes signed halfwords from this
record while composing its runtime output. The same named offset is now used
by `GameStateClearRecord426A`, which confirms the accessor and clearing routine
operate on one object. A direct typed lookup through the IWRAM root pointer
reproduces all 28 bytes without register hints or integerized addresses.


## Task pass-through hook (2026-09-20)

`RuntimeReturnArgument` at 0x080066B8 is a deliberate identity hook: it returns
its sole argument unchanged. The task-creation path first tests a value through
this hook and later stores the same hooked value in the new task. The one-line
C function reproduces the original `bx lr`; an explicit two-byte zero tail
preserves the following function's alignment.

## Decimal string formatter (2026-09-20)

`FormatDecimalString` at 0x08002404 converts a nonnegative integer to decimal
text. It writes remainders from least-significant to most-significant, reverses
the completed digit range in place, and appends a zero terminator. Its caller
uses the result to render a numeric UI value.

The original loop shape comes from an ordinary unbounded `for` loop whose
increment advances the output index and whose body exits when the combined
divide-and-assign expression reaches zero. Keeping the quotient test in that
expression preserves the quotient in r0 for both the comparison and the
single-digit terminator. The reverse loop uses signed character promotion,
which accounts for the ROM's `ldrsb`. This source reproduces all 108 bytes
without register constraints, address arithmetic, volatile accesses, or inline
assembly.

## Hidden core string-length helper (2026-09-20)

The six raw words at 0x080025A4 are a complete 24-byte Thumb function rather
than literal data. `CoreStringLength` advances through a byte string, counts
bytes until its zero terminator, and returns that count. The ordinary C loop
reproduces every instruction exactly and is also the natural source shape used
by the independently located `ByteStringLength` at 0x0807A210.

No direct branch or stored Thumb pointer to 0x080025A5 was found in the ROM, so
the recovered descriptive name does not claim a known caller or subsystem.
The duplicate body is retained because both independently placed functions are
present in the original ROM.

## Battle-character runtime settings (2026-09-20)

`ApplyBattleCharacterRuntimeSettings` at 0x08016B44 has a live caller in the
battle setup path. It indexes the typed 120-byte `BattleCharacterDefinition`,
adds the two unsigned halfword runtime offsets, then conditionally queues the
following type/value/duration triplet when duration is nonzero. Declaring the
seven identity fields as `u16` is supported directly by the ROM's five `ldrh`
instructions; their previous `s16` declaration had no decoded user and was too
broad. Named indexes now record the field roles established by this caller.

The callee at 0x080086B0 is named `RuntimeQueueOffsetRecord` from its complete
behavior: it appends a four-byte type/value/duration record to the secondary
runtime's 16-entry queue and shifts older records when full. Its larger body
remains assembly pending a separate clean-C recovery. The wrapper itself
reproduces all 40 bytes with ordinary structure access and no compiler hints.
The stale decompilation-manifest name for the already recovered character-table
accessor at 0x08011674 was also synchronized with its source and symbol name.

## Battle actor runtime-header reset (2026-09-20)

`ResetBattleActorRuntimeHeader` at 0x08016B6C reads the signed actor and part IDs
at owner-state offsets 360 and 361, resolves the corresponding live actor
record, invokes the existing state initializer at 0x08016BA4, and clears record
bytes 0, 1, and 18. Named offsets preserve what is established without
inventing meanings for the first two header flags.

The direct byte-pointer form reproduces all 56 bytes, including agbcc's
construction of offsets 360 and 361 and its literal pool. It uses normal typed
pointer arithmetic, contains no raw software address or code-generation hint,
and has one confirmed caller in the battle setup path. The larger initializer
at 0x08016BA4 keeps its provisional symbol and remains assembly until its full
state layout is decoded.

## Directional tile-edge correction pair (2026-09-20)

`HitBoundsGetHorizontalTileCorrection` at 0x0800D4E8 and
`HitBoundsGetVerticalTileCorrection` at 0x0800D518 are matching 48-byte
siblings used throughout field collision and movement. Each converts a 16.16
position to pixels, combines it with the near and far `HitBounds` edges, and
returns a 16.16 correction to the nearest eight-pixel tile boundary. East and
south use the far edge; the other directions use the near edge.

The paired bodies establish the field selection and the `MapProbeDirection`
constants without guesswork. Assigning the shifted correction back to the
`fixedPosition` parameter before returning is ordinary source-level reuse of a
dead parameter; it reproduces the ROM's final `lsls r1` followed by `adds r0,
r1`, while returning the expression directly lets agbcc shift r0 in place.
Both functions otherwise share the same direct arithmetic source shape and
need no register declarations, volatile accesses, address casts, or inline
assembly.

## Game-state effect-slot accessor (2026-09-20)

`GameStateGetEffectSlot` at 0x0800F994 returns one of eight 32-byte effect
records at game-state offset 0x413C, indexed by the caller. It was previously
recorded as blocked on register pressure: the ROM keeps the IWRAM root's
pool address live across the index scale and dereferences it afterward, and
every arithmetic C shape tried put both operations together instead.

The fix was structural, not a scheduling trick: declaring
`struct IwramGameStateRootLayout` (a fixed-offset prefix ending in the
`gameState` pointer) and reading through it as a typed struct member,
rather than computing `gIwramBase + GAME_STATE_ROOT_IWRAM_OFFSET` as raw
pointer arithmetic each time, reproduces the ROM's instruction order and
register choice directly. `GameStateClearBlock413C` was updated to share the
same named `GAME_STATE_EFFECT_SLOTS_OFFSET`/`GAME_STATE_EFFECT_SLOT_SIZE`
constants instead of the bare `0x413C`/`256` literals it used before.

## More game-state root record getters (2026-09-20)

Three more single-stride getters off the same `IwramGameStateRootLayout` root
used by `GameStateGetEffectSlot`: `GameStateGetRecord3F3C` (0x0800D648,
+0x3F3C, 8-byte stride), `GameStateGetRecord403C` (0x080106E8, +0x403C,
8-byte stride), and `GameStateGetHitRegion` (0x08011464, +0x1090, 16-byte
stride). All three matched first try once written through the typed struct
member rather than raw `gIwramBase + offset` arithmetic -- the same fix that
unblocked `GameStateGetEffectSlot`, confirming this is a general technique for
the whole family rather than a one-off.

`GameStateGetHitRegion` is the real name, not an offset placeholder:
`include/hit_region.h` already declared this exact function under its ROM
address (`struct HitRegion *sub_08011464(s32 id);`), and `src/hit_region.c`'s
five other functions were already written calling it by that name. `struct
HitRegion` (active + HitRect + mode = 16 bytes) matches the recovered stride
exactly, confirming the identification. The function now lives beside its
struct in `hit_region.c` rather than with the other offset-named getters in
`runtime_accessors.c`.

The other two getters' callers give no naming evidence yet, so they keep the
established `GameStateGetRecordNNNN` convention. `0x0800D648`'s offset
(`0x3F3C`) is derived in the ROM as `0x3FDC - 160` from the same loaded root
constant, matching `GameStateGetBuffer3F38`'s already-documented
constant-reuse pattern; `0x080106E8`'s (`0x403C`) is `0x3FDC + 96` the same
way. Both reproduce exactly by writing the derivation in C
(`iwram->gameState + 0x3F3C + ...`) rather than a bare literal -- agbcc
folds the two-part IWRAM-root address into one pool word when the base is a
raw address literal, but not when it comes from the `gIwramBase` extern
symbol, so the symbol form is what lets the derivation show up as a separate
`sub`/`add` instruction the way the ROM has it.

## Attempted and reverted: fourth root-record getter (2026-09-20)

`sub_080099E0` (real name `group`-indexed per its established extern in
`src/runtime_buffers.c`: `s16 *sub_080099E0(u32 actor, u32 group)`) was
attempted with the same `RuntimeGetActorPartRecord` shape used successfully
for the three getters above. It did not match. The ROM's register choice for
this specific function is the mirror image of `RuntimeGetActorPartRecord`'s
(actor accumulates in r0 and the dereferenced base lands in r2, rather than
the reverse), because its trailing constant (0x538 = 167<<3) fits the
`movs`+`lsls` immediate-loading pattern while `RuntimeGetActorPartRecord`'s
0x4DC needed a full pool load -- a different constant-loading strategy that
changes which register is left free for the other operand. Six declaration
and addition-order variants were tried; none reproduced it. Left as `extern
s16 *sub_080099E0(...)` exactly as it was, per this project's rule against
forcing a register hint into the matching build.

## Actor state fields at `0x350` (2026-09-24)

The nearby routines `sub_08009F04` and `sub_08009F44` operate on the same
actor-indexed record used by the existing `RuntimeActor*` accessors. Their
caller sequences pass an actor index in r0; the functions multiply it by
1672, then access offsets `0x350`, `0x351`, `0x352`, and `0x354`. The first
routine sets `0x350` to one, stores the low byte of r1 at `0x351`, and clears
the word at `0x354`. The second clears the byte at `0x350`, halfword at
`0x352`, byte at `0x351`, and word at `0x354`. This supports an eight-byte
record view but does not establish the fields' gameplay meanings.

Readable candidates are in `src/nonmatching/runtime_actor_state_350.c`.
The field offsets and store order match the disassembly. The candidates remain
nonmatching: straightforward base reuse emits a different register layout;
recomputing the base for each typed field access introduces extra callee-saved
registers for the constants. Neither difference has a source-level explanation
yet, so the ROM implementations remain assembled. The candidates make the
confirmed memory behavior available to later caller and layout analysis
without claiming a completed C match.

## Field actor direction selection (discovered 2026-09-24; matched 2026-09-29)

`sub_08017D48`, called from the field actor update routine at `0x080130A0`,
translates held GBA direction keys into movement state. Cross-reference its
eight calls to `KeyInputAnyHeld` against that matching function at `0x0807A160`:
the masks are `KEY_UP`, `KEY_LEFT`, `KEY_RIGHT`, and `KEY_DOWN`, with vertical
input checked first. The second and third pointer arguments receive an
eight-way movement code and an auxiliary code; the first points to a signed
four-way facing value. Movement codes are 1 through 8 clockwise from up,
while zero means no direction. Diagonal input preserves the matching horizontal
facing when applicable; otherwise it changes facing to the vertical direction.
The helper's return is one for any direction and zero for none.

This recovers the input-to-movement state mapping but not the full movement
system. The helper's value mapping is recovered (3 for rightward movement, 7
for leftward movement), while the meaning of the auxiliary byte, the next-stage
velocity or motion selection, and the movement routine's interpretation of
KMP attributes remain open. The helper now matches byte for byte as
`FieldActorUpdateDirectionFromInput` in `src/map_field.c` (260 bytes), and both
assembly callers use its typed prototype in `include/map_events.h`.

The matching candidate exposed one behavioral error in the old reference:
left-only input writes auxiliary value 7, the same as diagonal-left input;
value 3 belongs to rightward movement. The ROM does not need a separate code
temporary: it keeps a shared result initialized to one, clears it only on the
no-direction path, and returns it from a common epilogue. Replacing constant
early returns with branches to that shared return produced the saved r9
lifetime and the ROM's block layout. A separate code temporary instead moved
the auxiliary pointer and result into r9/r8 opposite the ROM. The final two
bytes are zero alignment and are represented by the local `AT()` tail object,
not the assembler's default Thumb `nop`. Full `make compare` reports the
original 16 MB ROM SHA-1.

## Field actor overlap selection (2026-09-24)

`sub_08018A9C` receives two output pointers, a four-way step direction, signed
X/Y coordinates, and the actor's corner-offset bounds. It applies a four-pixel
cardinal step, then scans 32 records from each of two collections. The first
collection pairs `GameStateGetRecord610(i)` (44-byte stride; position at +10/+12)
with `GameStateGetRecord3F3C(i)` (eight-byte rectangle). The second pairs
`GameStateGetRecord0B90(i)` (script-sprite position at +10/+12 and active /
hit-bounds bits) with `GameStateGetRecord403C(i)` (eight-byte rectangle).
Rectangles overlap only when all four comparisons are strict, so touching an
edge is not a hit. Among overlaps, `CalculatePointDistance` selects the nearest
candidate. The comparison accepts equal distances, making later records win a
tie; the second collection is searched last and therefore wins ties against
the first. The first output is zero for the +0x610 collection and one for the
script-sprite collection. The second output is the winning index. Neither is
written when no candidate is found.

The candidate in `src/nonmatching/field_actor_collision_query.c` expresses that
behavior with named input types and byte offsets. It remains outside the build:
the corresponding routine has not yet been matched. The +0x3F3C and +0x403C
rectangles are parallel to the candidate records, but the exact ownership and
relationship to the script sprite's embedded `HitBounds` are still unknown.
This is entity-overlap evidence for the field movement path, not evidence about
KMP collision attributes.

## Test-infrastructure note: struct alignment differs between host and target

Fixing `tests/test_hit_region.py` after `GameStateGetHitRegion` moved from a
mock stand-in to the real `IwramGameStateRootLayout`-based accessor surfaced
a genuine host/target ABI difference worth remembering: the struct's
`gameState` field sits at byte offset 0x3FDC on the real ARM target, which is
4-byte aligned and needs no padding there. A pointer is 8 bytes on the x86-64
host used to build test `.so` files, and needs 8-byte alignment, so the host
compiler silently pads the struct and moves `gameState` to a different real
offset. Writing test scaffolding through a raw `*(u8 **)(gIwramBase+0x3FDC)`
byte offset while the real source reads `iwram->gameState` through the typed
struct reads back garbage with no error, since both sides compile fine and
the mismatch only shows up as wrong pointer values at runtime. The fix is for
test scaffolding to write through the same struct type the real code reads
through, never a raw offset that assumes the target's field layout.

## Rejected match reversed: consumable inventory scan (2026-09-20)

`CountConsumableInventoryCopies` (0x08057078) had been formally rejected
earlier this project (see `docs/PRET_AUDIT.md`'s "Rejected match" entry) as
needing a pointer/`u32` union purely to steer register allocation, with its
natural candidate parked in `src/nonmatching/consumable_inventory.c`. Revisiting
it with the two techniques discovered this session -- splitting one compound
computation into ordered statements to independently control both
*instruction order* and *register role* -- reproduced it byte-exact using
only the natural fixed-point-stepping shape the candidate already had:

- The candidate computed `entry = gMapGenerationRoot + 0x31D0;` before
  `indexFixed = 1 << 16;`. The ROM computes the constant `0x10000` *first*,
  then the pointer add. Swapping the two statements' order alone flips which
  variable becomes the register-allocator's `r1` vs `r2`, matching one but not
  both.
- Splitting `entry`'s computation further -- reading `gMapGenerationRoot`'s
  value into its own statement *before* the `1<<16` constant, then adding the
  `0x31D0` offset *after* -- reproduces the ROM's actual sequence: dereference
  the root, then compute the constant, then combine root+offset into the loop
  pointer. Neither "compute entry first" nor "compute the constant first" as a
  single statement reaches this; the ROM interleaves the two computations, and
  only a matching three-way split does too.

Confirmed instruction-for-instruction and byte-for-byte via direct
`arm-none-eabi-objdump` comparison of the assembled candidate against
`baserom.gba`, not just `agbcc_probe.py`'s printed mnemonics (which showed a
harmless 2-operand-vs-3-operand-immediate `adds` display difference that
turned out to be the same encoding at the byte level -- always verify with
the actual assembled bytes when a probe diff looks like a real mismatch but
the function is otherwise identical). `src/nonmatching/consumable_inventory.c`
is now deleted; the real function lives beside its sibling
`ConsumableInventoryGetSlot`/`ConsumableInventoryClearSlot` in
`src/runtime_accessors.c`. `audit_provenance.py` now reports 1822/1822.

This is a general lesson beyond this one function: a "rejected match" or
"needs a register hint" conclusion reached before the shared-statement-order
technique was known should be treated as provisional, not final, and is
worth a second attempt with it -- see `docs/COMPILER_HINT_CLEANUP.md` and
`docs/AGBCC_CODEGEN.md`.

## Partial progress: SpriteAffineAllocate (2026-09-20)

`src/nonmatching/sprite_affine_allocate.c` had two real bugs, both found by
comparing its generated instructions directly against the ROM disassembly
rather than re-reading the C: `~(state->flags10 | state->flags14)` computed
OR-then-NOT where the ROM computes NOT-then-BIC (`~flags14 & ~flags10`, De
Morgan's law, not just a different spelling of the same OR), and
`(high << 16) | (u16)low` zero-extended `low` where the ROM's `asrs`
sign-extends it -- a real behavioral difference for negative `low`, not only
a codegen one. Both fixed; the candidate is otherwise unchanged and still
does not match. What remains is that the ROM preserves `key` in r8 (with the
Thumb high-register push/pop dance that requires), while every C shape tried
keeps it in the unsaved `ip` register instead, needing no such dance -- a
register-pressure threshold difference, not an instruction-order one. Recorded
in the candidate's own header for the next attempt.

### Affine allocator caller and source-shape follow-up (2026-09-22)

The two call sites at 0x0807C650 and 0x0807CB0E pass the same values first to
`SpriteAffineFind` and then, after a `-1` result, to `SpriteAffineAllocate`.
Both sites explicitly sign-extend the second and third values from halfwords.
This confirms that the two values form a coordinate-like pair used to build
the stored transform; it is no longer only an inference from the allocator's
shift and OR instructions.

A by-value coordinate-record hypothesis was compiled and rejected. It makes
agbcc extract the low component through r0, whereas the ROM narrows the third
scalar argument in r2 immediately after narrowing the key. Scalar parameters
remain the better ABI model.

The allocator itself is closer than the earlier note recorded. Ordinary
promoted `s32` locals for the signed values, together with an explicit shared
result path, naturally reproduce the high-register save, `key` in r8, the
unit mask in `ip`, the entry offset in r6, the signed narrowing order, and the
ROM's success/failure control-flow layout. A search of all 5,040 setup orders
that respect real data dependencies also found clean forms with the packed
transform in r4. It did not recover the remaining r3/r5 slot/availability
allocation or the transient r4-to-r7 global-root handoff. This narrows the
unresolved problem without adding a compiler control; the exact routine stays
in named assembly.

## Fixed `make check-modern` (2026-09-20)

`MODERN_CFLAGS` used `-nostdinc` (correct, for a freestanding GBA target) but
was missing `-Itools/agbcc/include`, so `src/libc/callocr.c`'s `#include
<stddef.h>` failed even though the real build resolves it from exactly that
directory. Adding the path only got one file further: `-nostdinc -Iinclude
-Itools/agbcc/include` alone left `HAVE_MMAP` undefined by the time
`callocr.c` reaches its `#ifndef HAVE_MMAP / #define HAVE_MMAP 1` fallback,
taking newlib's host-mmap branch and reaching for `sys/mman.h`, which does
not exist even in the real agbcc include tree. The real build's own libc
compile rule (`$(BUILD)/src/libc/%.o` in the Makefile) already defines
`-DABORT_PROVIDED -DHAVE_GETTIMEOFDAY -DARM_RDI_MONITOR -DINTERNAL_NEWLIB`,
which correctly gates that branch out; `MODERN_CFLAGS` needed the same
defines, not code changes to the vendored newlib source. The final blocker
was `src/libc/findfp.c`'s genuine 1990s K&R-style function definitions
(`std (ptr, flags, file, data)` with only some parameters typed below),
which a default-standard modern GCC now treats as a hard `-Wimplicit-int`
error rather than a warning; `-std=gnu89` restores the older, permissive
behavior without touching the vendored file. `make check-modern` now exits 0
(warnings only, its documented purpose) across all 126 tracked sources plus
every `src/nonmatching/*.c` candidate.

## Nonmatching candidate matched: SpriteFixedSqrt (2026-09-20)

`SpriteFixedSqrt` (0x0807D9F0) had been rejected as needing a compiler-steering
shape ("Tested natural declaration, assignment, branch, and expression
shapes... assign the estimate and constant to the opposite registers from the
original"). It matches byte-for-byte with two changes to the existing
candidate's shape, both found by tracing register roles through the ROM
disassembly rather than by trial and error:

- `estimate = __divsi3(input << 12, previous); estimate += previous;` as two
  statements relocates the division's result out of r0 (where agbcc
  naturally leaves a call's return value) into a second register for the
  `+=`. Combining them into one expression,
  `rounded = __divsi3(input << 12, previous) + previous;`, keeps the whole
  rounding chain that follows (`+= sign bit; >>= 1`) in r0 throughout,
  matching the ROM's own `adds r0,r0,r4 / lsrs r1,r0,#31 / adds r0,r0,r1 /
  asrs r0,r0,#1` exactly. This also produces the ROM's `adds r1, r4, #0`
  before the `bl` (setting up the divisor argument explicitly) instead of
  silently reusing whatever `r1` happened to still hold, since that reuse is
  only valid by coincidence for a specific C shape, not a real invariant --
  the ROM's redundant-looking copy is functionally necessary across loop
  iterations, not stylistic.
- The initial `if (input >= one) estimate = input; else estimate = one;`
  had its branches in the opposite order from the ROM's actual comparison
  polarity (`bge`, not `blt`) and consequently put the `0x1000` constant in
  a different register (r0 instead of r1). Writing the mirror-image
  `if (input < one) estimate = one; else estimate = input;` -- logically
  identical, but matching which condition the ROM actually tests -- fixes
  both at once, since the register choice was downstream of the branch
  polarity, not independent of it.

Confirmed byte-for-byte via direct `arm-none-eabi-objdump` comparison, not
just probe-tool mnemonics. `src/nonmatching/sprite_fixed_sqrt.c` is deleted;
the real function lives beside its callers in `src/sprite_math.c`.
`audit_provenance.py` now reports 1823/1823.

## Sharpened deferral: SpriteResourceFindGroup (2026-09-20)

`src/nonmatching/sprite_resource_find_group.c` had a real bug, not just an
unmatched shape: its low-path lookup manually computed
`u32 byteOffset = low << 4; byteOffset = (u32)descriptor->level0 + byteOffset;`,
which compiles to the wrong instruction encoding entirely (`adds r0,r0,r1`,
raw bytes `0x1840`) versus the ROM's `adds r0,r1,r0` (`0x1808`) -- genuinely
different bytes, confirmed by assembling and reading the raw halfword, not
just comparing objdump's printed mnemonics. Replacing the manual arithmetic
with plain array indexing, `descriptor->level0[low]`, matches the loop's own
already-correct `descriptor->level0[middle]` pattern and gets the add's
logical operand order right (level0 first, the shift second) -- narrowing
the gap to a swap of which physical register (r0 or r1) holds the shift
versus the freshly-loaded `level0` pointer at that specific post-loop site.
Two further restructurings (indexing `low` directly, and copying it into a
fresh local first) left that swap unchanged, suggesting it is tied to `low`
being a long-lived loop-counter register at that point rather than a
freshly-derived value like the loop's own `middle` -- the loop's identical
array-indexing C matches byte-for-byte, which rules out the indexing
approach itself as the problem.

## Resolved: SpriteRuntimeGetFields8C4 (2026-09-20)

Corrects an earlier note in this file (the batch-C entry above) that called
this one abandoned. It matches. The batch-C attempts all read the cached
block pointer for the third field too (an inline macro, or a named local),
which is exactly what agbcc's common-subexpression elimination collapses
into the same load as the first two fields. The ROM does not do that: after
using the cached pointer for the first two fields, it re-reads the global
`gSpriteRuntime` fresh (via `SPRITE_RUNTIME_BLOCK`, not the local `block`)
for the third. Writing that redundant reload explicitly --
`*third = *(u16 *)(SPRITE_RUNTIME_BLOCK + SPRITE_RUNTIME_FIELD_8C8);`, right
next to `*second = *(u16 *)(block + SPRITE_RUNTIME_FIELD_8C6);` which still
uses the cached local -- reproduces the ROM's own redundant reload instead
of fighting the optimizer's CSE with `volatile`. No trick was needed beyond
writing the mismatched-source-identifier shape the ROM's original C
apparently had. Confirmed byte-for-byte via direct `arm-none-eabi-objdump`
comparison and then a full `make compare` after integration (asm cut from
`asm/code/code_0800C0.s`, all five `bl sub_0808053C` call sites across
`code_0000C0.s`/`code_0780C0.s`/`code_0800C0.s` and the two callers in
`src/scene_native.c` renamed to `SpriteRuntimeGetFields8C4`, manifest entry
added). The out-parameters are `s16 *`, matching the pre-existing caller
convention in `scene_native.c` rather than the `u16 *` used during
exploration -- purely a signature choice, the mechanism above is unaffected
by signedness. `audit_provenance.py` now reports 1824/1824.

## Stale-claim audit, and a new decompile it turned up (2026-09-20)

User-requested scan for "abandoned"/"unmatchable" claims across this file
and `PRET_AUDIT.md` that might no longer hold, prompted by
`SpriteRuntimeGetFields8C4` (above) having been exactly that kind of stale
claim. Found three more, all pure documentation lag -- the underlying
functions were already matched elsewhere and nobody updated the note that
called them unresolved: the hit-region lookup ("Deferred neighboring
lookup" above, actually `GameStateGetHitRegion`, matched earlier this same
session), the `PmbDeckMake`/`DeckMake`/`ShuffleDeckCopy` trio (matched in
`src/mapping.c`, unrelated to when this file's "3 of 4 unknowns remain"
note was written), and `GameStateGetResourceCounter` in `PRET_AUDIT.md`
(contradicted by its own "now matches" note two paragraphs earlier). All
three corrected in place rather than deleted, keeping the original text for
its mechanism detail.

One claim checked out as real and still open, and turned into a new match:
`sub_08055F4C`, the 84-byte-record resolver referenced at the top of this
file and again in `PRET_AUDIT.md`'s "left in assembly" note. Both notes
described the same register swap (agbcc puts the resolved index in r2 and
the root-slot address in r1; the ROM has them the other way round) and both
were accurate -- but neither had a formal `src/nonmatching/` candidate, so
per the four-part correct-deferral bar this was prose, not a deferral.
Retesting with `agbcc_probe.py --bytes` (the tool fixed earlier this
session) found the swap was a block-order artifact, not a genuine register
allocation difference: every prior candidate wrote `if (index == -1) return
...;` with the compute-and-return path as the implicit fallthrough, which
is backwards from the ROM's `if (index != -1) { ...; return ...; } return
(u8 *)-1;` shape (compute-and-return as the immediate fallthrough after
`bne`, failure path at the very end). Writing the condition the ROM's way
around puts the index back in r1 and the root-slot address in r2 as a side
effect of the fallthrough order, and reproduces every remaining instruction
and register exactly -- confirmed with `--bytes` before touching the real
build, then with a full `make compare` after integration. Now
`GameStateFindRecord35E0` in `src/game_state_records.c` (0x08055F4C, 60
bytes including its literal pool), called from over thirty raw `bl` sites
across six `asm/code/*.s` files plus two `src/*.c` files, all renamed.
`audit_provenance.py` now reports 1825/1825.

## Bug report: "some items still show Japanese text" in the English build (2026-09-20)

Traced to a confirmed root cause, not a missing translation table (both the
445-entry ÄRM table and 13-entry consumable table are 100% translated, and
all five direct name/description accessors are already bridged and working).

`sub_080537D8`, already identified in `src/menu_text.c`'s header as "the ARM
deck/status renderer", builds an item-description popup: it loads a window
graphic via KMP, positions it, and for a nonzero id fetches
`ItemGetDefinition(id)` and `strcpy()`s the description straight out of
`gArmDefinitions[id].description` -- bypassing `ItemGetDescription()` and
its English translation hook entirely, because this function is still raw
asm and cannot call into the C-side hook. The `id == 0` ("nothing here")
case is worse: it raw-copies a hardcoded Japanese literal at 0x080887F4 with
no translation path at all. Called from ten sites (two per caller) across
five separate regions of the ROM: `code_0580C0.s:1410/1458`,
`code_0580C0.s:6926/6972`, `code_0600C0.s:7753/7803`,
`code_0680C0.s:2969/3010`, `code_0680C0.s:6038/6082`.

Confirmed via direct `arm-none-eabi-objdump` disassembly of the real ROM
bytes, not `asm/code/code_0500C0.s`'s own text -- the automated split.py
recursive-descent tool hex-dumps this entire function as opaque `.4byte`
data, because its neighbor (the 27-way jump-table dispatcher
`sub_0805593C` immediately before it in the same section) defeated its
control-flow boundary detection. The icon labels (category from
`->field64`, element from `->element`) are *not* part of the bug: they
already read through pointer tables at 0x081B07CC/0x081B07E4, which
`src/menu_text.c` already swaps to English text in place.

A full byte-exact decompile was attempted and got very close -- every call
target, struct field offset, and pool constant confirmed correct against
the real ROM bytes via `agbcc_probe.py --bytes` -- but diverges from the
ROM's register allocation starting at the first instruction: the ROM
sign-extends the narrowed id/x/y parameters (`asrs`) while every C shape
tried compiles to zero-extension (`lsrs`) for the same two uses (compare-id-
to-zero, shift-x/y-left-by-16), both of which are genuinely insensitive to
extension method. Five source shapes were tried and rejected: explicit
`(s16)` cast, native `s16` parameters, splitting the narrow-before-call from
the shift-after-call across the one intervening `KmpLoadResource` call
(matching the ROM's own two-phase instruction order exactly), multiplying
by 65536 instead of shifting, and cross-checking real caller argument setups
for a signature hint. Documented as a correct deferral in
`src/nonmatching/arm_description_popup.c` -- the struct layout, all
sub-call targets, and both branches' parameter-block differences (field08,
field12, and the task callback pointer all differ between the id != 0 and
id == 0 paths) are confirmed, not guessed, making this one of the more
solidly-understood deferrals in the project despite not reaching a match.

### sub_080537D8 English bridge: confirmed fix, blocked by a linker quirk

The behavioral fix does not need a byte-exact match -- `sub_080537D8` stays
untouched for the Japanese build, and only the English build needs a
replacement, following the project's established bridge pattern
(`item_name_bridge.s` etc.). `src/english/arm_description_popup.c` is that
replacement: same logic as the nonmatching candidate, but the description
routes through `EnglishTranslateSingle()` instead of a raw `strcpy()`, and
the `id == 0` literal now has a translation (`text/runtime_strings.txt`,
"Nothing here.", added and confirmed picked up by `build_english.py`: 5185
exact row mappings, 0 rejected, up from 5184).

Every existing bridge target is already-decompiled C, recompiled with
`-DENGLISH=1` and substituted via `filter-out` in `mar_english.elf`'s
object list -- clean because the *whole file* gets excluded and replaced,
so there is never more than one definition of the symbol in the link.
`sub_080537D8` is raw asm sharing one assembled object
(`asm/code/code_0500C0.o`) with roughly fifty unrelated, already-correct
functions, so that pattern does not apply: excluding the whole object would
lose all fifty.

Five distinct mechanisms were tried to redirect just this one symbol
without disturbing the other fifty, and all five broke `mar_english.elf`'s
`.rom` section by exactly 16 bytes (`ld: ROM image is not 16 MB: a fragment
changed size`, `.english` LMA overlapping `.rom` LMA by 0x10):

1. `objcopy --strip-symbol=sub_080537D8` on a copy of `code_0500C0.o`, used
   in place of the original via `filter-out` (the same substitution
   mechanism the C bridges use, applied to an object instead of a source
   file). Section-by-section byte comparison (`objdump -h`) confirmed the
   stripped copy is otherwise byte-identical to the original -- same 34
   `.rom.*` sections, same sizes, same total (30172 bytes) -- so the break
   is not from any actual content difference.
2. `objcopy --localize-symbol=sub_080537D8` instead of stripping (keeps the
   symbol for tooling, just makes it non-global). Same break.
3. `ld --wrap=sub_080537D8`, `code_0500C0.o` left completely untouched.
   Same break.
4. `ld --defsym=sub_080537D8=<bridge symbol>`, `code_0500C0.o` untouched.
   Same break -- and this is the one that pinned down the actual trigger,
   see below.
5. `ld --allow-multiple-definition` with the bridge object's position in
   `objects.rsp` moved to immediately before `code_0500C0.o` (or before the
   whole `$(OBJS)` list), so the bridge's definition is encountered first
   and wins under ld's default multiple-definition resolution. Same break.

The critical isolation: `--allow-multiple-definition` with `objects.rsp` in
its *default* order ($(OBJS) before $(ENGLISH_OBJS), i.e. the *original*
`sub_080537D8` encountered first and winning) links a byte-perfect 16 MB
`.rom` every time -- it just doesn't fix the bug, since callers still reach
the untranslated original. The moment *any* mechanism, however different,
succeeds in making the override actually take effect, the same 16-byte
overflow appears. This was confirmed with `--defsym` pointed at a resolved
numeric address (a two-pass link: link once to discover the bridge
function's real address, then re-link with that literal address) rather
than a symbol name, ruling out symbol-to-symbol cross-referencing as the
mechanism -- the trigger is specifically "`sub_080537D8`'s resolved value
differs from wherever `code_0500C0.o`'s own `.rom.000537D8` section
naturally places it", independent of *how* that's achieved.

This strongly implicates `ld_script.ld`'s `KEEP(*(SORT_BY_NAME(.rom.*)))`
scheme (every fragment gets a `.rom.<offset>`-named section, concatenated
in name order with no explicit padding) interacting with symbol overrides
in a way not fully diagnosed -- possibly the size computation for a
`.rom.*`-named output section assumes its anchoring symbol resolves inside
it. Not pursued further: this is `ld_script.ld`/`ld_english.ld`
infrastructure shared by the whole project, and mis-patching it to chase
one symbol risks a much larger regression than the bug it would fix.

The confirmed-correct C fix
(`src/english/arm_description_popup.c`, `src/english/arm_description_popup_bridge.s`)
is committed but **not wired into the Makefile** -- `make english` builds
exactly as it did before this investigation. Whoever picks this up next has
a complete behavioral fix ready and a precise reproduction of the blocker;
the remaining work is either finding the actual linker-script fix, or a
different integration mechanism entirely (e.g. a post-link binary patch of
the five call-site `bl` targets instead of overriding the symbol).

## New decompile: `_close_r` (2026-09-21)

Swept `asm/code/*.s` for function-entry `.rom.*` sections that are still
`sub_08XXXXXX` (never renamed, i.e. never previously attempted, as opposed
to the many `src/nonmatching/` candidates that already carry a documented
register-allocation blocker). `sub_080868BC` (44 bytes, between the already-
matched `_calloc_r` and `GetNewlibReentrancyState`) was one of a handful
small enough to be worth a quick look.

The disassembly is a two-argument function that zeroes a fixed IWRAM word,
calls a `bl` target that `arm-none-eabi-nm` resolves to `_close`, and on a
`-1` result with that IWRAM word still nonzero, stores it through its first
argument before returning. `asm/iwram_symbols.s` already carried a
`.thumb_set _close_r, 0x080868BD` placeholder alias -- a previous session
had already worked out the identification (also visible from
`src/libc/stdio.c:91`'s existing `_close_r(fp->_data, fp->_file)` call) but
left the address as an assembly stub. That alias is exactly newlib's
standard `_close_r(struct _reent *ptr, int fd)` reentrant wrapper:
`errno = 0; if ((ret = _close(fd)) == -1 && errno != 0) ptr->_errno = errno;
return ret;` (`_errno` is `struct _reent`'s first member, so storing through
`ptr` at offset 0 is exactly `ptr->_errno = ...`).

The one real wrinkle: `agbcc_probe.py`'s default flags include
`-mthumb-interwork`, and probing this function under that flag produces a
split epilogue (`pop {r4,r5}` / `pop {r1}` / `bx r1`) instead of the ROM's
single `pop {r4, r5, pc}` -- a real byte-level difference, not a display
artifact. The actual `$(BUILD)/src/libc/%.o` Makefile rule does not pass
`-mthumb-interwork` (`old_agbcc -O2 -fno-builtin` only), and compiling
through that exact pipeline (per `PRET_STANDARDS.md` 8a) reproduces the
ROM's epilogue exactly. Worth remembering for any other `src/libc/` probe:
check the real per-directory Makefile flags before trusting the probe
tool's default invocation for a final decision.

The `errno` reference itself is also notable: plain `#include <errno.h>`
usage in this project compiles `errno` to `*__errno()` (a real `bl
__errno`), confirmed by probing `errno = 0;` in isolation. But the ROM's
`_close_r` has no such call -- it loads a fixed IWRAM literal (`0x03006124`)
directly. A bare `extern int errno;` (bypassing the `<errno.h>` macro)
reproduces that directly-addressed shape exactly, confirming the real
source for this file declared `errno` itself rather than including the
header. `0x03006124` sits in the previously-unlabelled 4-byte gap between
`gSpriteRuntime` (`0x03006120`) and the already-aliased `end`
(`0x03006128`); it's now a named `.set errno, 0x03006124` alias in
`asm/iwram_symbols.s`, alongside the project's other fixed IWRAM globals,
rather than an organically-placed `.bss` variable (this project's `.bss`
section pulls only from `build/src/libc/syscalls.o`, so a new global
declared in a different file would not land at a chosen address through
ordinary declaration order).

New file `src/libc/closer.c`, wired into the Makefile's per-file
`LIBC_ADDR_closer := 000868BC` (same whole-file section-rename mechanism as
every other `src/libc/*.c`, not the per-function `AT()` macro used by
ordinary `src/*.c`). The stale `_close_r` alias and the raw asm block are
both removed. `audit_provenance.py` now reports 1826/1826.

## New decompile: `_fstat_r` (2026-09-21)

Immediate neighbor of `_close_r` above -- `sub_080868F4` (44 bytes,
right after the newly-decompiled `GetNewlibReentrancyState`) already had a
`.thumb_set _fstat_r, 0x080868F5` placeholder alias in
`asm/iwram_symbols.s`. Same reentrant-wrapper shape as `_close_r`, three
parameters instead of two (`_fstat_r(struct _reent *ptr, int fd, struct
stat *buf)` forwarding to `_fstat(fd, buf)`), `bl` target confirmed via the
same manual Thumb `bl`-offset decode used earlier this session
(`0x08086902` + 4 + imm = `0x080867cc`, which `arm-none-eabi-nm` names
`_fstat`). New file `src/libc/fstatr.c`, `LIBC_ADDR_fstatr :=
000868F4`.

This one caught a real mistake before it reached `make compare`: cutting
`sub_080868F4`'s raw-asm block (and the two internal labels folded into the
same function, `sub_08086910`/`sub_08086918`) also removed the *only*
`.section .rom.000868F4, "ax"` directive in that stretch of the file. The
`abort` implementation right after it has no `.section` line of its own --
in the original disassembly it silently inherited section placement from
whatever preceded it, which happened to be `sub_080868F4` before this
change and became a much earlier, wrong section (`.rom.00086834`, still
open from three functions back) after the cut. The symptom was not a
missing-symbol link error but a byte-identical *build* that failed
`make compare` with ~45 small scattered diffs (every relative branch whose
displacement crosses the resulting 188-byte gap encodes differently) --
worth remembering as a signature: a cut that silently swallows a
`.section` line produces exactly this pattern, not a link failure. Fixed by
adding `.section .rom.00086920, "ax"` immediately before `abort:`, matching
the section-per-decompiled-cut convention already used everywhere else in
this file. `audit_provenance.py` now reports 1827/1827.

## Three more newlib reentrant wrappers: `_write_r`, `_lseek_r`, `_read_r` (2026-09-21)

Same cluster, same shape as `_close_r`/`_fstat_r` above, each with a
pre-existing `.thumb_set` placeholder alias already naming them (this whole
newlib-reentrancy neighborhood had apparently been identified by symbol in
an earlier session but never actually matched in C). `bl` targets confirmed
the same way as before (manual Thumb `bl` offset decode, cross-checked
against `arm-none-eabi-nm`): `_write_r` (`sub_08086834`) calls `_write`
(`0x0808660c`), `_lseek_r` (`sub_08086948`) calls `_lseek` (`0x080865dc`),
`_read_r` (`sub_08086978`) calls `_read` (`0x08086510`). New files
`src/libc/writer.c`, `src/libc/lseekr.c`, `src/libc/readr.c`; `LIBC_ADDR_writer
:= 00086834`, `LIBC_ADDR_lseekr := 00086948`, `LIBC_ADDR_readr := 00086978`.

Applied the `.section` lesson from the `_fstat_r`/`abort` cut immediately:
the new trampoline stub right after `_read_r` (`sub_080869A8`, a `bx pc`
ARM/Thumb mode switch -- left in assembly, it's genuine inline-asm-shaped
code, not a decompile candidate) got its own explicit
`.section .rom.000869A8, "ax"` in the same edit that cut `_lseek_r`/`_read_r`,
avoiding a repeat of the same silent-section-inheritance bug. `make compare`
passed on the first attempt this time.

`isatty` (`sub_08086940`, between `abort` and `_lseek_r`) was investigated
and *not* decompiled: its real compiled body is only 4 bytes (`movs r0,#1;
bx lr`), matching every `int isatty(int fd) { return 1; }`-shaped probe
tried, but the ROM has 4 extra bytes right after it -- a second, dead
`bx lr` followed by a zero halfword (confirmed from the raw ROM bytes
directly, not just objdump's `.word`-grouping, so it isn't a display
artifact). No source shape found reproduces a duplicate trailing branch;
this is likely dead code from whatever the real conditional looked like
(a compare-based `isatty` that both arms happen to reduce to `return 1`
under `-O2`), but it wasn't identified. Left as the original raw asm,
alias undisturbed, rather than force a match or guess at a source shape
with no way to confirm it beyond byte count.

`audit_provenance.py` now reports 1830/1830.

## `_sbrk_r`, the last reentrant wrapper in this cluster (2026-09-21)

`sub_080862E0` (44 bytes, immediately before the already-matched `__sread`)
also had a pre-existing `.thumb_set _sbrk_r, 0x080862E1` placeholder alias.
Same shape as the others, one forwarded argument instead of two or three:
`_sbrk_r(reent, incr)` calling `_sbrk(incr)`. `bl` target decoded to
`0x08086790`, which `arm-none-eabi-nm` names `_sbrk` -- and `mallocr.c`'s
own `#define MORECORE(size) _sbrk_r(reent_ptr, (size))` (already present in
this project, gated on `INTERNAL_NEWLIB`) independently corroborates the
name. The return type is `void *`, and the failure check compares against
`(void *) -1` rather than a plain `-1` int, matching `_sbrk`'s own
`caddr_t`/pointer return -- confirmed to compile to the identical
`movs r0,#1 / negs r0,r0 / cmp` sequence either way, so the pointer
comparison is the *correct* source shape, not just a coincidentally-equal
alternative.

The trailing two bytes the original disassembly had labeled as a separate
tiny function, `sub_0808630A: lsls r0, r0, #12`, are not real code at all --
they're the upper halfword of `_sbrk_r`'s own 4-byte errno-address literal
pool word (`0x03006124`), split across two disassembler labels the same way
`GetNewlibReentrancyState`'s pool word or other "hidden data read as
instructions" cases earlier in this project were. No separate handling was
needed: the compiled `errno` literal reference reproduces that whole word,
`sub_0808630A` included, automatically.

This closes out the whole visible cluster of pre-aliased-but-undecompiled
newlib reentrant wrappers found this session (`_close_r`, `_fstat_r`,
`_write_r`, `_lseek_r`, `_read_r`, `_sbrk_r`) -- six real decompiles from
one identification method (grepping `asm/iwram_symbols.s` for `.thumb_set`
aliases whose target address still has no matching `decompiled.json`
entry). `isatty` and `abort`, the two remaining raw-asm functions in this
same neighborhood, are addressed above and left as assembly (an unexplained
4 extra bytes, and genuine SWI/r8-handling inline-asm shape, respectively).
`audit_provenance.py` now reports 1831/1831.

## `__malloc_lock`/`__malloc_unlock`: two no-op hooks (2026-09-21)

A different aliased-but-unmatched pair, found by the same
grep-`asm/iwram_symbols.s`-for-`.thumb_set` method applied to the whole
file rather than just the newlib-reentrancy neighborhood. `sub_080859C4`
and `sub_080859C8` (right before `_Balloc`, in the malloc cluster) were
each already `bx lr` with 2 bytes of padding -- an empty function body.
`mallocr.c`/`freer.c`/`callocr.c` already declare and use them
(`#define MALLOC_LOCK __malloc_lock(reent_ptr)` etc., gated on
`INTERNAL_NEWLIB`), confirming the names and the `struct _reent *`
parameter; this target has no threads to lock against, so both bodies are
simply empty. New file `src/libc/malloclock.c`, `LIBC_ADDR_malloclock :=
000859C4`, holding both functions (they compile into one 8-byte `.text`
section, same as every other multi-function `src/libc/*.c` file in this
project).

This is the first multi-function `src/libc/*.c` file added this session,
and it caught a real manifest-format assumption:
`tools/audit_provenance.py` keys its linked-section lookup by the *start
offset of the compiled section*, so it expects exactly one
`decompiled.json` entry per linked section, not one per function -- the
same way the existing `stdio.c` entry (`__sread`, size 196) already covers
four real functions (`__sread`/`__swrite`/`__sseek`/`__sclose`) under one
name and one combined size. An initial attempt with two separate 4-byte
entries failed with `Unexpected linked provider: __malloc_lock` (the
second function's offset has no section of its own to look up). Fixed by
merging into a single `{"addr": "080859C4", "size": 8, "name":
"__malloc_lock", ...}` entry, matching the established convention rather
than inventing a new one.

`audit_provenance.py` now reports 1832/1832.

## First real game-logic decompile this session: `ActorPartInitTask` (2026-09-21)

A genuinely different kind of target from the rest of this session's work:
not a library stub with a pre-existing alias, but an actual task callback
found by scanning `asm/code/*.s` directly for small (`<=140` byte),
never-touched (`sub_08XXXXXX`, no alias, no prior nonmatching attempt)
standalone raw-asm functions -- the same method that first turned up the
newlib cluster, just continued past it. `sub_0800E64C` (84 bytes) was one
of three candidates this pass surfaced; the other two
(`sub_080094B4`, `sub_0807CDE0`) are untried and remain for later.

Identification: `src/task_adapters.c`'s `CreateIndexedPendingTask()`
already names it as the callback for an 8-byte-payload task
(`CreateTask(..., sub_0800E64C, 1, completion, 8)`) storing `index` and
`value` at payload +0/+4 -- exactly matching the ROM reading those same two
offsets at entry. Its two `bl` targets, decoded the same manual Thumb-offset
way used throughout this session and cross-checked against
`arm-none-eabi-nm`, resolve to `RuntimeGetActorRecord` and
`ScriptCompletePendingTasks` -- both already-named, already-matched
functions, which fixed the parameter types and confirmed the general
"task callback that finishes itself" shape already established elsewhere
in this codebase (`FinishTask`, the `task->completion` sentinel-write
pattern, etc.).

Logic: skip entirely if the part record is already initialized (signed
byte +0 nonzero) *and* still busy (signed halfword +0x14 nonzero) --
otherwise (fresh record, or idle) clear the record's first 168 bytes, set
halfwords +0x28/+0x2A to 256, mark byte +8 as 3, and complete the task.
Two real shape lessons from getting this byte-exact:

- The dual-condition guard had to be written as one short-circuiting
  `if (a != 0 && b != 0) return;` rather than nested ifs, matching the
  ROM's `beq`-to-init / `bne`-to-skip pair exactly (nesting would read the
  halfword unconditionally, an extra ROM-absent load).
- Assigning the repeated `256` constant to two halfwords needs a named
  `u16` local assigned once and reused, not two separate `= 256` statements
  or an inlined `128 << 1` written twice -- either of those makes agbcc
  materialize the constant into a scratch register first (`r1`) and copy it
  to the real destination register (`r0`) for the second store, one extra
  instruction the ROM doesn't have. The same "materialize once, assign
  through a local" fix as the zero/sign-extension issue documented
  elsewhere in this project's docs, just for a repeated immediate instead
  of a repeated narrowed value.

The build itself caught one more real thing after the instruction-level
probe already matched: the function's own trailing 2 bytes (needed to keep
the next function's section on an even boundary) came out as `c0 46`
(a Thumb `nop`, the assembler's own default alignment filler) instead of
the ROM's literal `00 00`. Fixed with the same `AT(<same address>) const
u8 ...Tail[2] = {0, 0};` companion-declaration convention already used
throughout this codebase (see `include/rom_section.h`'s own comment on
sharing one section name between a function and its tail) -- not a new
technique, just the first time this session needed it, since every libc
wrapper up to this point either ended in a literal pool (self-aligning) or
landed on a boundary by chance.

Landed in `src/runtime_buffers.c` (where `RuntimeGetActorRecord`'s other
callers already live) as `ActorPartInitTask`, not `src/task_adapters.c`
(that file's own header comment says it is deliberately just the
constructors, "the address suffix remains until the callbacks' gameplay
roles are known" for the callback bodies themselves). `task_adapters.c`
updated to reference the real name.

`audit_provenance.py` now reports 1833/1833.

## `RuntimeActorInitFields338To344` (2026-09-21)

The second of the two remaining small-standalone-function candidates from
this session's `asm/code/*.s` scan. `sub_080094B4` (84 bytes) takes an
actor index and two values; it writes the two values to the actor's
+0x33C/+0x340 fields, resets +0x344 to -1, and caches the return of
`SpriteResourceFindGroup(0, "A_WIN_G")` at +0x338 -- `SpriteResourceFindGroup`
is the same function whose own register-allocation blocker was investigated
(and correctly deferred) earlier this session, so its identity and
signature were already known, just not this caller.

Two real mechanical lessons, both different from anything hit earlier this
session:

- **Manual decoding of a `bl` split across a `.4byte` grouping can silently
  hide a second instruction.** The raw disassembly showed
  `.2byte 0xF072 / .4byte 0x6829FB55` right after the call setup; the `bl`
  itself only consumes the first two halfwords (`0xF072`/`0xFB55`) -- the
  third halfword, `0x6829`, is a separate `ldr r1, [r5, #0]` instruction
  that a naive "it's one grouped blob" reading would miss entirely (an
  earlier hand-decode of this exact function briefly concluded r1 was
  surviving the call unmodified, which would have been invalid codegen).
  `arm-none-eabi-objdump -D -b binary --disassembler-options=force-thumb`
  against the raw ROM bytes decodes this correctly where the stale,
  symbol-grouped ELF disassembly does not; prefer it whenever a `.4byte`
  or mixed `.2byte`/`.4byte` grouping appears mid-function.
- **A repeated `base + fieldOffset + actorOffset` pointer expression gets
  merged by the compiler even when field offsets differ per statement**,
  because `base + actorOffset` is textually the common piece across all
  four statements regardless of source-written operand order (addition
  reassociates freely under `-O2`). The ROM never merges this: it computes
  each field's offset constant first, adds the cached actor-record base
  (kept in `ip`, a call-clobbered register reused only because nothing
  crosses a call boundary except the last field), then adds the actor
  offset last, for every field independently. The fix wasn't reordering
  the addition in source (that alone didn't change the compiled order) --
  it was using a freshly-assigned `u32 field` local for the offset
  constant, written as `field + base + offset` (constant first), and,
  critically, *not* caching `base` across the `SpriteResourceFindGroup`
  call at all: the last field statement reads `gSecondaryRuntime` directly
  rather than through the cached local, which reproduces the ROM's
  post-call reload exactly (agbcc rematerializes a cheap global read
  rather than preserving a call-clobbered register across a call).

Also needed a new named ROM string constant: the `"A_WIN_G"` resource-group
key is existing raw ROM data at `0x08086C84`, embedded mid-instruction-
stream in `asm/code/code_0800C0.s` the same "hidden data disguised as
opcodes" way several other strings already are in this project (compare
`gResourceSpBa04`/`gResourceTestE02` in `code_0880C0.s`). Using a plain C
string literal instead produced a *second*, compiler-emitted copy of the
same 8 bytes and an 8-byte-oversized ROM (caught immediately by
`make compare`'s size-mismatch report). Fixed the same way those other
resource-name constants are: added `.global gResourceAWinG` /
`gResourceAWinG:` at the exact existing byte offset in the `.s` file
(no byte content changed) and referenced it as `extern const char
gResourceAWinG[];` from C instead of writing the string inline.

`audit_provenance.py` now reports 1834/1834.

## `SpriteAffineWriteDispatch` (2026-09-21)

The last of the four small-standalone-function candidates identified by
this session's `asm/code/*.s` scan (`sub_080868BC` through `sub_0807CDE0`).
`sub_0807CDE0` (112 bytes) is a plain `switch (mode)` dispatcher: it
narrows `angle`/`scaleX`/`scaleY` to `s16` once, then forwards to one of
`SpriteAffineWriteNormal`/`SpriteAffineWriteMirrored`/
`SpriteAffineWriteAlternateAxis` -- mode 3 calls `SpriteAffineWriteNormal`
again but with `angle` rotated a half turn first (`+2048` of the 4096-unit
angle space used throughout `src/nonmatching/sprite_affine_matrix.c`).
Any other mode value falls straight through to the epilogue. All three
call targets are the ones already investigated (and correctly left in
assembly) earlier this session in `sprite_affine_matrix.c`'s own header
comment -- their own byte match remains blocked, but this *caller* matches
independently: it only needs their names and signatures (recovered from
`src/nonmatching/sprite_affine_matrix.c`'s existing declarations), not
their bodies. New file `src/sprite_affine_matrix.c` holds just the
dispatcher, `extern`-declaring the three still-assembly functions rather
than duplicating or colliding with the nonmatching candidates (`src/nonmatching/*.c`
is excluded from the default build, only compiled under `NONMATCHING=1`
for `make check-modern`, so there is no link conflict either way).

Getting the register allocation *and* instruction order both right at once
took real iteration -- the two pulled in opposite directions depending on
how `scaleY` (the fourth, stack-passed argument) was captured:

- Narrowing `scaleY` into its own local *immediately* (`y = (s16)scaleY;`,
  as its own statement early in the function) reproduced the ROM's actual
  register choice (`index`->r4, `scaleY`->r5) but put the narrowing
  instructions in the wrong order (scaleY narrowed before angle/scaleX).
- Deferring the narrow (`y = scaleY;` early, `y = (s16)y;` as a separate,
  later statement) reproduced the right *order* but flipped the registers
  back (`index`->r5, `scaleY`->r4).
- The fix needed both: separate named locals for *all three* narrowed
  values (`a`, `x`, `y`, not reusing the parameter names), each narrowed
  with its own single combined statement, declared and narrowed in the
  same order the ROM computes them (angle, then scaleX, then scaleY last,
  even though scaleY's raw stack load happens first for scheduling
  reasons). Reusing the parameter names for `a`/`x` (as in earlier
  attempts) or narrowing `y` before `a`/`x` both independently broke the
  match; only the combination of fresh locals *and* the ROM's own
  narrowing order for all three at once reproduced it exactly.

Also needed the same `AT(<same address>) const u8 ...Tail[2] = {0, 0};`
trailing-padding fix as `ActorPartInitTask` earlier this session (the
function's own last instruction doesn't land on a 4-byte boundary, and the
assembler's default alignment filler is a `nop`, not the ROM's literal zero
bytes).

`audit_provenance.py` now reports 1835/1835. This closes out every small
standalone-function candidate this session's initial scan turned up.

## Starting on dungeon generation: `GeneratedMapResize` (2026-09-21)

User-directed shift in scope: dungeon generation specifically. The
easy-standalone-function method that worked all session doesn't apply
here -- `asm/game_table_handlers.s`'s ~300 function-pointer-table-referenced
`sub_*` addresses are large, deeply-interleaved raw-asm blocks (one is over
20KB), not clean single-function sections. Instead, traced from the
already-decompiled dungeon-generation *native command table* entries in
`src/game_tables.c` (the `DungGen*`/`Dung*` script natives, e.g. row 72
`DungGenResize` -> `ScriptNativeMapConfigure2`) down to the real logic
those thin wrappers call -- `src/mapping.c` already has ~15 such native
wrappers, each forwarding to one or two `sub_08070XXX`/`sub_08072XXX`
functions that are the actual generator internals, still raw. This gives a
natural, sized-by-difficulty work queue for the rest of this area:
`sub_0807017C` (152 bytes, done below), `sub_08070DA8` (472 bytes),
`sub_08070F80` (316 bytes), `sub_08070620` (296 bytes), up through
`sub_08070238` (~1000 bytes) and much larger ones beyond that
(`sub_08072C14` alone is ~20KB -- almost certainly the core room-layout
algorithm, not attempted this pass).

`sub_0807017C` (called by `DungGenResize`/`ScriptNativeMapConfigure2`,
which forwards the script's two u16-narrowed arguments straight through)
turned out to be a close sibling of the already-matched
`MapGenerationRelease()` a few dozen bytes earlier in the same file: it
frees the *same* two heap blocks at `+0x650`/`+0x654` (reusing
`MapGenerationRelease`'s own already-established `MAP_GENERATION_BLOCK_650`/
`654` macros), calls the same `HitRegionDisableAll()`/`sub_08010A2C(0,0)`
pair, then goes further -- clears the map's core 0x668-byte state via
`memset`, caches that size at `+0x64C`, writes the new width/height, and
reallocates the two blocks sized to the new `width*height` cell count
(4 bytes/cell at `+0x650`, 2 bytes/cell at `+0x654`, matching the already-
documented `struct GeneratedFieldMap::cellRoomIndices`). In other words:
`GeneratedMapResize()`.

One real struct-accuracy finding: `struct GeneratedFieldMap`'s existing
`u8 unknown14[0x640]` field (in `include/map_generation.h`) is 4 bytes too
long -- it currently swallows what this function reveals is actually a
distinct field at `+0x650` (the map's own per-cell 4-bytes-wide array,
parallel to but different from `cellRoomIndices` at `+0x654`). Not fixed
in this pass (`MAP_GENERATION_BLOCK_650`/`654` offset macros were used
instead, matching `MapGenerationRelease`'s own existing style exactly,
since neither function accesses the struct through named fields); flagged
here for whoever next touches this struct, since shrinking `unknown14` to
`0x63C` and naming the new field is a safe, purely-additive fix once its
role is understood.

Getting the exact shape right needed one more subtlety on top of the usual
narrowing/CSE lessons: the two heap-block addresses (`generation+0x650`,
`generation+0x654`) had to be computed into **named pointer locals**
(`slot650`, `slot654`) assigned once near the top and reused for both the
free and the later allocation-result store, rather than writing
`generation + MAP_GENERATION_BLOCK_650` as a fresh expression at each site.
The ROM caches these two addresses in `r9`/`sl` across five intervening
function calls (two frees, `HitRegionDisableAll`, `sub_08010A2C`,
`memset`) rather than recomputing them from the still-live `state` pointer
at the point of use, even though recomputing would be cheaper -- only an
explicit, reused local variable reproduces that register-lifetime choice.

New file additions live in `src/mapping.c` beside `MapGenerationRelease`,
reusing its existing extern declarations and macros. `memset` needed its
own new `extern void *memset(void *, s32, u32);` (no prior usage anywhere
in this project's `src/`); agbcc emits a harmless "conflicting types for
built-in function" warning for it regardless of the exact parameter types
tried (`int`/`unsigned int` also warns) -- not fixable without a forbidden
compiler-flag change, doesn't affect codegen or the audit, and the byte
match is confirmed directly.

`audit_provenance.py` now reports 1836/1836.

## Dungeon-generation dependency map, and a resolved correct deferral (2026-09-21)

Continuing into the dungeon-generation area (user-directed), the next
queued item, `sub_08070DA8` (472 bytes, the real logic behind
`DungGenStart`/`ScriptNativeMapClearDState`), turned out to depend on two
more undecompiled functions rather than being self-contained. Both were
investigated; one is now fully resolved (semantics confirmed, a genuine
correct deferral properly documented), the other remains a real open item.
`sub_08070DA8` itself is not decompiled yet -- recorded here so the next
pass doesn't have to re-derive this.

**What `sub_08070DA8` does, confirmed by direct disassembly reading:**
looks up the room record for the generation state's current cell
(`cellRoomIndices[currentCell]`, `rooms[roomIndex]`, both established
fields), calls `KmpLoadField(&rooms[roomIndex].unknown00[2], 0, 0)` --
revealing that `struct GeneratedMapRoomRecord`'s `unknown00[20]` actually
begins with a 2-byte prefix followed by a null-terminated resource-name
string used to load the room's field graphic (not fixed in this pass,
flagged for whoever next touches that struct, same as the `unknown14`
finding from the `GeneratedMapResize` entry above) -- then calls
`sub_080714CC(state, 1)`, sets a flag field at `+0x644` to either 0 or 8
depending on that call's result, and finally loops 8 times calling
`CreateSpriteResetTask(*(state+0x644) + i, 0, 0)` for `i` = 0..7 (a
sprite/task ID range read from the *same* `+0x644` field just toggled,
immediately run since `mode==0`). **[SUPERSEDED]** this originally said
`+0x64C`; re-verified against a direct force-thumb disassembly while
finishing this function below and it's `+0x644`, the field this same
function just normalized to 0 or 8 -- i.e. the loop is choosing between two
8-slot sprite-ID ranges (0-7 or 8-15) based on whether the map-generation
task was just (re)started, not reading an unrelated counter.

**Resolved: `sub_0801097C` is `CreateSpriteResetTask`.** A
`#ifdef NONMATCHING`-guarded candidate for this exact address already
existed in `src/task_constructors.c` (`u8 *CreateSpriteResetTask(s32
sprite, s32 mode, s32 *result)`, calling `CreateTask(gSecondaryRuntime +
64, (void *)((u32)ScriptSpriteResetTask + 1), 0, result, 8)`, storing
`sprite`/`mode` at the new task's +32/+36, calling
`ScriptAddPendingTasks(1)`, and running the task immediately via
`sub_08080BDC(task)` when `mode == 0`). Re-verified this candidate's logic
directly against `arm-none-eabi-objdump -D -b binary
--disassembler-options=force-thumb` output for the raw ROM bytes (not the
stale symbol-grouped ELF disassembly, nor the possibly-stale candidate
comment) -- every field write, call, and the conditional immediate-run
step are confirmed correct.

The one remaining gap is a single register-allocation choice: the ROM
loads the callback function's address into `r7` early (immediately after
`manager`, both as back-to-back PC-relative pool reads), then copies
`r7`->`r1` only right before the call, because `r1` is needed as a scratch
register in between to push the literal `8` onto the stack for
`CreateTask`'s 5th argument. Six C shapes were tried against this one
call -- the existing cast form; a plain `(void *)ScriptSpriteResetTask`
cast without the `+1`; `manager` and `callback` each pulled into their own
named locals in every declaration order; and a named `u32 size = 8;` local
for the stack argument -- and every one keeps the callback address in
`r1` alone with no `r7` hop, regardless of argument or declaration order.
This is the same class of gap as `SpriteAffineWriteDispatch`'s register
swap and the earlier newlib reentrant-wrapper cases this session: a real,
confirmed, correctly-deferred candidate, not a logic error. Documented in
place in `src/task_constructors.c` rather than moved to `src/nonmatching/`,
since it already had its own `#ifdef NONMATCHING` guard and AT() address.

**Still open:** `sub_080714CC`. Called from `sub_08070DA8` as
`sub_080714CC(state, 1)`, but the function itself (`push {r4,r5,r6,r7,lr}`
/ `mov r7,r9` / `mov r6,r8` -- a five-plus-register leaf, genuinely
substantial) reads *four* argument registers, meaning the other two
(`r2`, `r3`) carry whatever the caller's own register allocator left in
them at that specific call site rather than anything explicitly passed --
understanding it requires reconstructing what `sub_08070DA8` had live in
`r2`/`r3` at that point, not just reading `sub_080714CC` in isolation.
Also called from one other site (`asm/code/code_0700C0.s:895`, inside
whatever function owns that address -- not yet identified). Not attempted
this pass; a real next step, not a quick win.

**Dungeon-generation work queue**, established this session and worth
keeping current rather than re-deriving: from `src/mapping.c`'s already-
decompiled `DungGen*`/`Dung*` native-command wrappers (in
`src/game_tables.c`'s native table, rows 68-91), the still-raw generator
internals they call, roughly by size --
`sub_0807017C` (152 bytes) -- **done**, `GeneratedMapResize`.
`sub_080714CC` (108 bytes, embedded inside what was thought to be
`sub_080710BC`'s own byte range -- see below) -- **done**,
`CreateMapGenerationTask`.
`sub_08070DA8` (472 bytes) -- **logic fully confirmed, correctly deferred**
as `src/nonmatching/generated_map_start_generation.c`
(`GeneratedMapStartGeneration`); both prerequisites are now resolved
(`CreateSpriteResetTask`, `CreateMapGenerationTask`), but the function
itself has one remaining register swap (state pointer vs. a computed field
pointer land in r4/r5 opposite from the ROM) that resisted every C shape
tried.
`sub_08070F80` (316 bytes, `DungDispCoffer`) -- surveyed only; loops while
its argument is nonzero, calls into `GeneratedMapFindRuntimeRoom`
(matched) and the already-analyzed-but-blocked
`GeneratedMapFindFreeRuntimeRoom`/`sub_08070EA0` (`src/nonmatching/
generated_map_free_runtime_room.c`, a documented 2-byte correct deferral
from an earlier session), plus several more unidentified calls
(`strcpy`/`strcat`-adjacent resource-name building, `NfpOpenByName`,
task creation) -- the most complex of the three sized functions surveyed.
`sub_08070620` (296 bytes) -- not yet surveyed; no caller found from
`src/mapping.c`'s native wrappers, so its own caller needs identifying
first.
`sub_080710BC` (`sub_08070DA8`'s and two other callers' shared
map-generation task callback -- the generator's real state machine) is
smaller than this session's earlier ~4.4KB estimate, which turned out to
be measuring the gap to `sub_080721D4` without accounting for
`sub_080714CC` (now decompiled) sitting inside that same gap; its true
size is unknown until someone finds its real end boundary.
Beyond these: `sub_08070238` (~1000 bytes, `DungGenMake`'s real logic --
the actual "randomize/generate" entry point) and much larger functions
still further out (`sub_080721D4` ~2KB,
`sub_08072998` ~636 bytes, `sub_08072C14` ~20KB -- almost certainly the
core room-layout algorithm).

## Sprite-reset task constructor recovered (2026-09-21)

`CreateSpriteResetTask` at 0x0801097C now compiles from ordinary C and replaces
all 72 original bytes. The earlier candidate passed `ScriptSpriteResetTask` to
`CreateTask` but treated the immediate mode-0 invocation as a separate call to
`sub_08080BDC`. That address is actually the compiler's `bx r7` indirect-call
veneer. Keeping one typed `callback` local and invoking it after task creation
explains why the original preserves the callback in `r7`, including the
previously unexplained temporary use of `r1` for the payload size. agbcc emits
`_call_via_r7`; that symbol is now an alias at the existing veneer address.
The source has no register pin, inline assembly, volatile qualifier, or
integerized pointer. The stale nonmatching guard and duplicate assembly body
are gone, and all known callers use the descriptive name. `make compare`
confirms the complete ROM SHA-1 is unchanged.

## Map-generation task constructor recovered (2026-09-22)

`CreateMapGenerationTask` at 0x080714CC now compiles from ordinary C and
replaces all 108 original bytes -- the same `_call_via_r9` mode-0-immediate-
run shape as `CreateSpriteResetTask`/`CreateSoundFadeTask` above, just with a
larger (308-byte) payload and a different callback (`sub_080710BC`, itself
still raw assembly and not needed to match this caller). `sub_08080BE4`'s
`bx r9` veneer is now also aliased as `_call_via_r9`, matching the
`_call_via_r7`/`_call_via_sl` precedent already established for the other
two.

Three call sites confirmed via `arm-none-eabi-nm`/direct disassembly reading:
`sub_08070DA8` (`DungGenStart`'s real logic, `code_0700C0.s`), one caller
inside `sub_08070748` (`code_0700C0.s`, still unidentified), and one caller
in `code_0100C0.s` (also unidentified). The `mode` parameter is 1 at the
first two and 0 at the third, ruling out an earlier guess that it was always
1.

One real payload-shape lesson: writing the five struct-like field stores as
`*(s32 *)(task + N) = value;` with absolute task-relative offsets (60, 64,
68, 72, 76) matches logically but compiles 4 bytes short -- the ROM computes
an intermediate `payload = task + 32;` pointer once and stores through it
with small relative offsets (28, 32, 36, 40, 44) instead of folding the +32
into each store's own immediate. Both forms are valid Thumb encodings (the
offsets are well within the 5-bit/times-4 immediate range either way), so
the byte-count difference is a real, not cosmetic, mismatch -- caught
immediately by `make compare`'s "ROM image is not 16 MB" size-mismatch
report rather than a silent scrambling, since the assembler resolves it as
a hard link error when the referenced `_call_via_r9` symbol doesn't exist
yet, and after adding it, as an explicit size assertion failure.

**A genuine section-boundary bug, distinct from every earlier one this
session.** `sub_080714CC`'s raw bytes were embedded in the *middle* of the
`.rom.000710BC` section (i.e. inside `sub_080710BC`'s own address range, not
owning a `.section` directive of its own) -- confirmed by reading
`asm/code/code_0700C0.s` for the nearest preceding `.section` line, which
turned out to be `sub_080710BC`'s own declaration, ~650 lines earlier.
Cutting the raw bytes without action seemed safe by the same reasoning that
worked for every earlier cut this session (the section's own declaring line
was untouched) -- but that reasoning silently fails here specifically
*because* a new decompiled function's own `.rom.000714CC` section gets
inserted between the two halves by `SORT_BY_NAME`. Concretely: with nothing
added, `sub_08071538` (the code originally right after the cut, continuing
to the real end of `sub_080710BC`'s true byte range at 0x080721D4) silently
stayed part of the now-shrunk `.rom.000710BC` section; `SORT_BY_NAME` then
placed the new `.rom.000714CC` section *after* that entire merged blob
(since `"000714CC" > "000710BC"` alphabetically) instead of *between* the
two original halves. The result was a scrambled but still-16MB image --
`make compare` showed ~94 small scattered diffs across a huge address range
(0x0001xxxx through 0x0007xxxx), the same signature documented for the
`_fstat_r`/`ActorPartInitTask` cases, but this time from a cut in the
*middle* of a section rather than at a section's own start. Confirmed by
stashing the change and rebuilding (byte-exact with the stash applied,
confirming the diffs were real and not environmental) before finding the
fix: give the following code its own `.section .rom.00071538, "ax"`, named
for its own real address, so `SORT_BY_NAME` places all three pieces
(`000710BC` < `000714CC` < `00071538`) in the correct order. The lesson
generalizes: *any* cut from inside a shared multi-function raw section needs
a fresh `.section` for whatever follows, not just cuts that remove a
section's own declaring line.

`audit_provenance.py` now reports 1839/1839.

## Sound-player idle-wait constructor: three of four registers recovered (2026-09-22)

`CreateSoundPlayerIdleWait` at 0x08005830 (`src/nonmatching/sound_idle_wait.c`)
had the same misidentified-veneer problem as `CreateSpriteResetTask`,
`CreateSoundFadeTask`, and `CreateMapGenerationTask` above: the stale
candidate called `sub_08080BD4(waitValue)` directly, treating the compiler's
own `bx r5` indirect-call veneer as an opaque separate function instead of
recognizing that the original source called an already-computed `callback`
local. Declaring `void (*callback)(struct EngineTask *)`, assigning
`callback = SoundPlayerIdleTask;`, and calling `callback(task)` after
`CreateTask` fixed three of the four register mismatches at once: `index`
now correctly lands in r6 for its full lifetime, the returned task pointer
correctly reuses r4, and `callback` correctly survives in r5 across the
immediate `callback(task)` run. `sub_08080BD4`'s `bx r5` veneer is now also
aliased as `_call_via_r5` in `asm/code/code_0800C0.s`, matching the
`_call_via_r7`/`_call_via_sl`/`_call_via_r9` precedent established for the
other three constructors.

The jump table dispatching the nine `gSoundPlayerN` cases (0x08005864,
9 entries) reads as garbled pseudo-instructions under
`arm-none-eabi-objdump -D --disassembler-options=force-thumb` because the
tool misinterprets the table's raw address data as code when disassembling
it as part of a contiguous instruction stream; reading the same range with
`xxd` and decoding each 4-byte group as a little-endian address gives the
real table and confirms it matches a natural `switch` statement's `-O2`
shape exactly.

One register-choice gap remains and was not resolved: the ROM loads the
player's `status` field in place, overwriting the same register that
already held the `player` pointer (`ldr r0, [r0, #4]`), while every natural
C shape tried here -- a separate `player` pointer variable, folding the
switch to assign `status` per case with no pointer variable at all (which
agbcc still correctly re-merges into one shared load site), and `status`
typed both `u32` and `s32` -- loads into a fresh register instead
(`ldr r1, [r0, #4]`). This is the same class of narrow, register-choice-only
gap as `sub_08070DA8` (`GeneratedMapStartGeneration`) and
`SpriteAffineWriteDispatch`'s register swap elsewhere in this project, not a
logic error, and deliberately contorting the source to force a specific
register choice would be exactly the compiler-steering PRET_STANDARDS.md
prohibits. `sound_idle_wait.c` remains in `src/nonmatching/` with this one
instruction documented as the reason. `make compare` confirms the complete
ROM SHA-1 is unchanged (`src/nonmatching/*.c` is excluded from the default
build), `make check-modern` compiles the candidate cleanly, and
`audit_pret_standards.py`/`audit_provenance.py` both report clean.

## Two more `_call_via_rN`-shaped task constructors recovered (2026-09-22)

Auditing every unaliased veneer in the `sub_08080BC0`..`sub_08080BE8`
`_call_via_rN` block (`asm/code/code_0800C0.s`) for live callers turned up
two more `#ifdef NONMATCHING`-guarded candidates already sitting in
`src/task_constructors.c`, both with the same misidentified-veneer shape as
every fix in the two entries above:

- `CreateFieldCommandTask` (`sub_0800ECF8`, 0x0800ECF8) unconditionally runs
  its callback immediately after creating the task, via `sub_08080BD4` (the
  `bx r5` veneer, already aliased as `_call_via_r5` above).
- `CreateSpriteWaitTask` (`sub_08010A2C`, 0x08010A2C) conditionally runs its
  callback when `mode == 0`, via `sub_08080BD8` (the `bx r6` veneer, now
  also aliased as `_call_via_r6`). Its stale candidate additionally carried
  an unnecessary `(void *)((u32)ScriptSpriteResetAllTask + 1)` thumb-bit
  cast on the callback argument -- agbcc already sets the thumb bit on a
  thumb function's address automatically, so the cast was dead weight, not
  a needed fix; it's gone in the recovered version.

Declaring a `callback` local for each (as in every earlier fix here) and
calling it directly got both most of the way, but left one more mismatch:
the compiled code initially put a *different* pointer's literal-pool load
first from how the ROM orders it, because both candidates evaluated
`callback = <name>;` before computing the task's manager/owner pointer
expression -- agbcc pools literals in source order, so `callback`'s address
landed in the pool slot the ROM uses for the manager pointer and vice
versa, which cascaded into a different register choice for the owner/index
value and, in `CreateFieldCommandTask`'s case, calling the wrong veneer
entirely (`_call_via_r6` instead of `_call_via_r5`) because `callback`
itself ended up in the wrong register. This is exactly the
`manager`/`callback` local-ordering idiom already established by
`CreateSpriteResetTask` and `CreateMapGenerationTask` above (compute
`manager` first, then `callback`, then call `CreateTask(manager, (void
*)callback, ...)`) -- it just hadn't been applied to these two yet. Once
applied, both are full, byte-exact matches; the `#ifdef NONMATCHING` guards
around both are gone, and both are declared in `include/task_constructors.h`.

Both had live callers under their old `sub_` names outside
`task_constructors.c`: `CreateFieldCommandTask` from one `bl` site in
`asm/code/code_0080C0.s`; `CreateSpriteWaitTask` from one `bl` site in
`asm/code/code_0100C0.s` plus three C call sites (two in
`src/mapping.c`'s `MapGenerationRelease`/`GeneratedMapResize`, one in
`src/script_effect_native.c`'s `ScriptNativeSpriteWait`). All five are now
updated to call the descriptive name, matching this project's established
"all known callers use the descriptive name" convention.

Both functions' raw byte ranges needed removing from `asm/code/*.s` to let
the new C actually compile in (they were real, uncut assembly bytes under
`#ifdef NONMATCHING`-guarded candidates that were never wired into the
default build before). `CreateFieldCommandTask` was the last function
inside a shared six-function `.rom.0000E7EC` section in `code_0080C0.s`, so
its cut (through its own two-word literal pool) needed the following code
(`sub_0800ED5C`, already-existing separate raw assembly, not decompiled)
given a fresh `.section .rom.0000ED5C, "ax"` -- the same section-boundary
rule from the `CreateMapGenerationTask` entry above, this time at a
section's tail rather than its middle. `CreateSpriteWaitTask` already owned
its own `.rom.00010A2C` section outright (bordered on both sides by
already-decompiled functions with their own sections), so removing it
needed no follow-up section fix at all.

`audit_pret_standards.py` reports 0 errors/0 warnings/19 exceptions;
`audit_provenance.py` reports 1839/1839; `make compare` confirms the
byte-identical 16 MB ROM.

## `CreateSoundWaitTask` cleaned up using the same idiom (2026-09-22)

Not a new decompile -- `src/sound_wait_create.c` already matched -- but a
followup search (`grep` for `sub_08080B` across `src/*.c`) turned up one
more already-matching file using a hack the `_call_via_rN` insight makes
unnecessary. Its old comment read "The original source reused argument
registers across CreateTask. Keeping those lvalues preserves agbcc's
allocation while the control flow stays C" -- the C literally repurposed
the `result`/`wait` *parameters* as disguised temporaries (`result =
(s32 *)SoundWaitTask; wait = (s32)CreateTask(...);`) to land the callback
and task pointer in specific registers, then called the veneer by its raw
`sub_08080BD4` name. Replacing that with the same `manager`/`callback`/
`task` locals used by every fix in the two entries above -- and calling
`callback(task)` instead of `sub_08080BD4((void *)wait)` -- keeps the exact
byte-identical ROM while reading like ordinary C. This confirms the
variable-reuse hack was never load-bearing: it was standing in for the
veneer recognition this session's insight now makes explicit. `make
compare` confirms the byte-identical ROM; `audit_pret_standards.py` and
`audit_provenance.py` both still report clean.

## Corridor-carving helpers recovered (0x08071848..0x08071A20)

The three generator helpers previously held only as an unlinked model in
`src/nonmatching/generated_map_carving_probe.c` now compile byte-for-byte in
`src/mapping.c`: `GeneratedMapHasCarveDirection` (88 bytes, including its
zero tail), `GeneratedMapCanCarveTwoCellStep` (148), and
`GeneratedMapGetPathNeighborShape` (236). The model's structure was wrong in
ways the ROM makes plain: the first argument is the `GeneratedFieldMap`
itself (width/height at +0/+2), the direction and mask-mode arguments are
`u8` (callers and callee narrow them), the carve probe is a `switch` with one
shared zero test after it, and the shape classifier narrows the grid index
and both coordinates to `u16`.

Two source facts completed the match. The carve probe reads `map->width` at
each use rather than caching it (see "Library division calls do not force a
field reload" in AGBCC_CODEGEN.md). The shape classifier compares each
coordinate with `(u32)map->width - 1` / `(u32)map->height - 1`: the ROM uses
unsigned `bcs` branches there, while the promoted `u16 - 1` expression is a
signed comparison. The model file was removed; its direction, neighbor-bit,
and shape-code values are now named in `include/map_generation.h`.
`tests/test_map_carving.py` compiles the three functions straight out of
`src/mapping.c` and checks them against an independent reference model on
randomized grids of several sizes, including out-of-range directions.


## Session search log, 2026-09-25: failures worth not repeating

Each entry records what was tried and the specific result, so the next
attempt starts past it.

**SRAM routines (0x08079EDC, 0x08079F1C, 0x08079F5C): the -O2 register swap
is unresolved; an -O1 match is recorded as evidence only.** At the project's
`-O2`, both agbcc snapshots swap the WAITCNT value and the `0xFFFC` mask
between r0 and r1 for every spelling tried, including the Nintendo SDK
`agb_sram.c` shape (`REG_WAITCNT = (REG_WAITCNT & ~3) | 3; while (--size !=
-1) ...`). Compiled at `-O1`, that same SDK source matches all three
routines byte for byte (VerifySram's only other difference is its zero
alignment tail). That fits a different library build policy but does not
prove one. Apparent compiler or configuration requirements in MAR have
repeatedly gone away once the source or codegen was better understood (for
example, `CreateSoundFadeTask`, `ObjectFreeNcdResources`, and
`CreateFieldEventTask`). Per the repository owner (2026-09-25), per-object
`-O1` is not to be adopted on this evidence alone. Unless independent
provenance establishes a different original compilation policy, treat the
`-O2` difference as an open source-shape problem. The routines stay in
assembly, and `src/nonmatching/sram_access.c` now holds the SDK shape.

**Sprite middleware (0x0807B000..0x0807E000) is not an optimization-level
case.** Given the SRAM result, the stubborn nonmatching sprite routines
(`SpriteAffineFind`, `SpriteProjectPoint`, `SpriteVectorRotateX`,
`SpriteInterpolationInit`, `SpriteResourceFindGroup`,
`SpriteBuildAffineMatrix`) were recompiled at `-O1`, `-O2`, `-O3`, and `-Os`
with both agbcc snapshots. None matched and none got materially closer, so
their blockers remain source-shape problems.

**SpriteResourceFindGroup (0x0807BB98), post-loop add.** Twenty-seven
spellings of the post-loop comparison (array index, pointer add, `&x[i]`,
`(u8 *)` byte offset, `low << 4`, `low[level0]`, `level0[high]`, and three
`if`/`order =`/`!memcmp` forms each) all produce the identical 5-byte
difference, as do `return`-inverted and `order`-variable tails. `for (;;)`
with the test inside the loop and a `goto` loop are much worse (116 and 48
bytes). The post-loop expression spelling is therefore not the variable; the
remaining difference is which of the shift and `level0` load local-alloc ties
to the add's output.

**ScriptRunFrameStep (0x08080070), natural typed form.** Writing the loop
directly through `struct ScriptContext`/`ScriptFrame` members (no union)
loses the ROM's reload of `state->frame` after the `u16` flag store, because
agbcc's type-based aliasing proves the halfword store cannot change a
pointer; the result is 79 bytes off. The existing union candidate's alias
model is needed for that reload, and its remaining `adds r0, r3; bics r0, r1`
copy is still unexplained.

**RuntimeActorSetFields350_351 / RuntimeActorClearFields350_357
(0x08009F04, 0x08009F44).** In both ROM routines every byte/halfword store
forms `(base + actor * 1672) + field`, but the final word store at +0x354
forms `(base + 0x354) + actor * 1672`. A typed `struct RuntimeActor` view
(indexed, macro, and `&array[i]` spellings) is 10 bytes off on the setter;
all 250 combinations of five per-statement address spellings (struct member,
two cumulative `u8 *` orders, two raw-sum orders, with and without a
pre-scaled `actor`) were brute-forced. The best (1 byte off) mixes forms in
an unnatural way and was rejected. The struct forms also emit
`adds r3, r2, r3` where the ROM has base as the destination. The clear
routine additionally keeps the scaled index in saved r4 and uses two zero
registers, which none of the forms reproduce (52 bytes off).

## Cell-record builder (0x08071A20): correct deferral

`sub_08071A20` (796 bytes, still assembly) converts the carving byte grid into
the 32-bit per-cell records at `GeneratedFieldMap` +0x650, in three passes:

1. Room cells (grid state 2) become `0x100`; wall cells (state 0) become
   `0x400`, plus a checkerboard parity bit (`2` for odd row/even column, `1`
   for even row/odd column).
2. Corridor cells (state 1) are classified with
   `GeneratedMapGetPathNeighborShape`. A new vertical corridor picks a random
   variant 0..3, ORs connection bits `0x10000 << (v + 8)` into the cell above
   and `0x10000 << (3 - v)` into the cell below, and stores `v | 0x200` plus
   both bits; a horizontal one uses `v + 4` and `15 - v` for the left and
   right neighbors. An existing corridor record copies its predecessor and
   forwards its link nibble (`0xF0000` vertically, `0xF0000000`
   horizontally). Odd rows (vertical) or odd columns/indices (horizontal) add
   `8` to the low-byte variant.
3. Every room cell retries `MapGenerationRandom() % 13` until the chosen
   entry of the 13-word table at 0x081BF9B8 contains all of the cell's
   connection bits, then ORs that pattern index into the low bits. That table
   is currently named `gBattleArenaVisibilityMasks`; this use suggests it is
   really a room connection-pattern table, but it has not been renamed yet.

The clean candidate is `src/nonmatching/generated_map_build_cell_records.c`
(155 bytes off). Source facts established while getting there, each verified
against the ROM:

- `GeneratedFieldMap` has a `u32 *cellRecords` at +0x650. The old
  `unknown14[0x640]` swallowed it; the header now declares
  `unknown14[0x63C]` followed by `cellRecords`. Accessing the records
  through that member is required: a `*(u32 **)((u8 *)map + 0x650)` cast
  lets agbcc skip the ROM's reload of the pointer after each store (744
  bytes, 636 off).
- The shifted connection bits are written inline in each store and repeated
  in the combined OR; agbcc's CSE reproduces the ROM's reuse. Precomputing
  them in locals changes the order (465 bytes off).
- One function-scope `value` serves as both the random variant and the copied
  predecessor record (the ROM keeps both in r5); block-scoped locals cost 140
  bytes.
- Each vertical branch has its own `(i / width) % 2` test; the ROM calls
  `__udivsi3` separately in both.
- Pass 2 must be `if (cell == 1) { ... }`; a `continue` guard changes the
  layout (636 off).

What still differs, and what was tried:

- Horizontal-continuation low byte: the ROM computes `value & 0xFF` and then
  `& 7` into fresh r0/r1 while `value` stays in r5. `(value & 0xFF) % 8`
  (and `% 8u`, `(value % 256) % 8`) keeps both ANDs but computes them in r5;
  `(value & 0xFF) & 7` folds to one AND; `(u8)value % 8` emits lsl/lsr. The
  else branch's `(u8)value + 8` emits lsl/lsr where the ROM has `& 0xFF`, but
  writing `& 0xFF` there changes the block layout (378 off).
- Pass 3's outer loop: the ROM jumps to a bottom exit test that reuses the
  height/width loaded by pass 2's test; agbcc copies the test to the loop top
  for every for/while/`continue`/no-init spelling and for four inner-loop
  spellings (`do`/`while`, `for (;;)` + break, `while (1)` + break, and the
  call inside the condition). A `goto` retry loop suppresses the copy
  (120 off) but loses the hoisting of the table address into sl, which shows
  the inner loop is a real loop; a fully `goto`-based outer loop is 184 off;
  `u32 j = i++` at the top of the body is 687 off. `old_agbcc` is 701 off.

## Maze-generator start cell and map layout (0x080717EC)

`GeneratedMapIsValidStartCell` (92 bytes including its zero tail) now
compiles from `src/mapping.c`. It accepts only an even cell index on an odd
row whose column and row are strictly inside the border. That is the lattice
the two-cell carve steps stay on; when it fails, the generator starts at
`width + 1` instead. The ROM calls the *signed* `__divsi3`/`__modsi3` here
(the carve helpers use the unsigned forms), so the cell is an `s32`, and the
`cell % 2` / `row % 2` tests compile to `& 1` because they are only compared
with zero. The final bound is written `if (row > 0 && row <= height - 2)
return TRUE;` because the ROM places the TRUE block before the FALSE block;
four separate early-FALSE returns invert that order (10 bytes off).

Tracing the generator (`sub_08070238`) established the rest of
`struct GeneratedFieldMap`, now declared in `include/map_generation.h` and
checked with a compile-time offset test during the change:

| Offset | Field | Evidence |
|---|---|---|
| 0x004 | `startCell` | generator stores the chosen start cell |
| 0x00C | `seed` | generator stores its seed, then calls `MapGenerationSeedRandom` |
| 0x018 | `runtimeRooms[64]` | generator clears 64 24-byte records here; `sub_08070EA0` and `GeneratedMapFindRuntimeRoom` index them |
| 0x624/0x626/0x628 | three halfwords | cleared by the generator (meaning unknown) |
| 0x648 | `arenaIndex` | `BattleRuntimeSetArena` writes it; the generator passes it to `GetBattleDefinition` |
| 0x650 | `cellRecords` | see the cell-record builder entry |
| 0x658 | `rooms` | the arena room-template table (`BattleRuntimeSetArena`'s "layout") |

`GeneratedMapRoomRecord` gains `connections` (+0, compared with a cell
record's low 12 bits; entry 0 holds the template count) and `name` (+2, the
KMP resource name, passed to `strcpy` before `.KMP` is appended). The
`GeneratedMapStartGeneration` candidate already loaded a field from +2, so
it now uses `room->name`. `GeneratedMapRuntimeRoom` gains `x` (+8) and `y`
(+0xC), which the generator sets to the spawn position in pixels.

`sub_08070EA0` (76 bytes, still assembly) returns `&runtimeRooms[0]` for
selector 0, the first inactive slot for selector -1, and NULL otherwise.
Every spelling tried stays 50 bytes off for the same two reasons: the ROM
keeps the loop index in r4 and the byte offset in r5 (agbcc swaps them), and
the ROM places the found-slot return block inline after the test where
agbcc moves it out of line. Tried: struct-member and `(u8 *)buffer + 24`
casts, `< 64` / `<= 63`, `u32` index, `continue`/`else if`/`switch` control
flow, `!active`, and `rooms + i` pointer arithmetic (50-55 bytes off); a
hoisted `room` pointer is 43 off but shorter than the ROM (68 bytes).

## Maze generator (0x08070238): correct deferral

`sub_08070238` (952 bytes, still assembly) is the procedural field generator
behind the DungGen natives. Its clean candidate is
`src/nonmatching/generated_map_generate.c`. It allocates a byte grid and a
`u16` cell stack, seeds `MapGenerationRandom`, loads the arena's room
templates, clears the grid/records/room indices and the 64 runtime rooms,
then carves a maze with a recursive backtracker: pick random directions
until `GeneratedMapCanCarveTwoCellStep` accepts one, push the cell, mark two
cells, repeat while `GeneratedMapHasCarveDirection`, and pop on dead ends,
remembering the cell reached at the greatest depth. Afterwards it marks the
odd-row/even-column lattice as rooms, builds the cell records, assigns each
room/corridor cell a random template whose connection mask matches, and
spawns the first runtime room at a tile with attribute 360 in the farthest
cell's KMP (`MAR.NFP` + template name + `.KMP`, both strings at
0x08089460/68 and not yet carved out of `code_0880C0.s`).

Source facts that moved the candidate closer (structural mismatch counted
with registers masked, out of about 450 instructions):

- **Loop-context `= -1` stores.** The ROM clears each runtime room's
  `roomIndex` with `ldrh`/`orr 0xFFFF`/`strh`. That is what agbcc emits for a
  plain `room.roomIndex = -1` on an `s16` inside a loop: the constant is
  hoisted into a register before combine can fold the store. Outside a loop
  the same statement is a single `strh`. No bitfield is needed; see
  AGBCC_CODEGEN.md.
- Runtime-room fields are cleared in the order roomIndex, +4, +0x10, x, y,
  active, scriptFlag (the ROM's address-register order).
- **The backtrack loop is goto-based** (`goto carve; backtrack: cell =
  stack[depth]; carve: while (...) ...; if (--depth >= 0) goto backtrack;`).
  The ROM enters by jumping over the pop, and the corridor constant `1` is
  CSE'd from the first store instead of being hoisted into a preheader,
  which only happens when loop.c doesn't see a loop. do/while and `for (;;)`
  shapes are 117-136 off; the goto form is 71.
- `depth` as `s32` with `(s16)` narrowing on the push reaches the ROM's exact
  952-byte size; an `s16` local sign-extends at every use instead (141 off).

What still differs: agbcc gives `cells` r9 and spills `depth`, while the ROM
does the reverse. That renames registers throughout (612 bytes) and makes the
frame 316 bytes instead of 320. Tried: 400 random orders of all 11 local
declarations (best 612, no improvement); `stack[depth++]`, a precomputed
`next` depth, and a `for` retry loop (no better); both multiply operand
orders in all three grid loops (no effect); `u16`/`s32` `cell` (worse or no
change). All 17 call targets are direct `bl`s, with no `_call_via_rX` veneer
and no callback lifetime, so the reused-callback explanation from
AGBCC_CODEGEN.md cannot account for the saved-register choice here.

## Generated-room transitions (0x08071538): tested nonmatching reconstruction

`src/nonmatching/generated_map_transition.c` reconstructs the complete
692-byte routine at `0x08071538..0x080717EC` as
`GeneratedMapTryTransition`. Its assembly definition, actor call site, and
`symbols.json` now use that name. It remains assembly in the matching ROM;
no compiled-C range is added to `src/decompiled.json`. The recovered
`GeneratedFieldMap` tail now names the 16.16 pending X/Y at `+0x65C/+0x660`
and transition direction at `+0x664`.

The actor dispatcher at `0x08013BA4` supplies coordinates and a KMP
attribute; the transition task reads the direction through the `+0x664`
literal at `0x08070A74` and the pending X/Y later in its room-placement
branches. The helper itself
proves the four directional cell displacements and connection-slot order.
See [generated-room transitions](map-and-script-runtime.md#generated-room-transitions)
for the full behavior, including writes that survive a failed connection.

The ordinary C candidate compiles to 656 bytes under the normal unchanged
agbcc flags. The first mismatch is already at `0x0807153C`: the candidate
keeps X in `ip`, Y in `r7`, and the connection index in `r6`; the ROM keeps
X/Y in `r7/r6` and the index in `ip`. This makes each index assignment one
instruction instead of the ROM's low-register move followed by a high-register
move. agbcc also removes the north band's explicit zero-index assignment
after the initial zero. Shorter branches change literal-pool placement as
well, so this is not a padding-only mismatch.

The isolated search checked the following genuine source alternatives
against assembled bytes from `baserom.gba`:

- A shared final mask selection versus separate room/corridor checks,
  reusing the connection variable for that mask, and caching the current
  cell in a 16-bit or 32-bit local did not recover the ROM's live ranges.
- Explicit signed lower/upper band bounds compiled like the unsigned
  subtract-and-range form. Byte/halfword slot-index types shortened the
  routine further; they did not reproduce its high-register assignments.
- Assigning destination coordinates back through X/Y locals, splitting
  assignments, reordering the three initial values, and moving the
  direction write before the cell-step assignment did not fix allocation.
- All 24 switch-case orders were checked; they produced 648–660-byte
  routines, with different branch layouts but no match. A shared failure
  label and explicit success labels around the band checks also failed.
- A block-local selected slot copied to the final index improved some byte
  differences while retaining the 656-byte size, but did not restore the
  missing high-register moves. GNU case ranges expanded into a much larger
  switch and were rejected. The retained candidate uses ordinary range
  checks, clear types, and no register hints or inline assembly.

Behavioral validation is deliberately separate from byte matching.
`tests/test_generated_map_transition.py` runs 262,656 host-side cases with
an independent table-driven expectation. Its optional ROM test compiles the
candidate with the real agbcc flags and runs both that Thumb and the original
ROM function in Unicorn over 6,144 cases, checking return values, all
`0x668` bytes of map state, and the selected cell record. Both tests passed
locally. The emulator sample includes all sixteen one-bit connections,
band boundaries, room/corridor precedence, random records, and 16-bit cell
wrap; it is behavioral evidence, not a claim of equivalence for arbitrary
aliased or invalid pointers.

The related 796-byte cell-record builder at `0x08071A20` was also revisited
without changing its checked-in candidate or assembly. Sharing the chosen
pattern with its existing `value` local, spelling both low-byte extractions
as masks, and inlining the initial record tests improved the isolated byte
comparison, but the final outer-loop test still duplicated at entry and
hoisted the record-pointer address differently from the ROM. Changing to
explicit loop labels affected that layout at the cost of other live ranges;
declaration permutations, signed-index variants, and retry-loop forms did
not yield a complete match. The earlier deferral remains in force.

Final verification: `make -j4` and `make compare` reproduce SHA-1
`5ed178bfbdf459867d64e5b91a9d9c72654e4051`; `make check-modern` passes.
All 204 host tests pass outside the sandbox (the sandbox blocks the Linux
system calls in three existing 32-bit harnesses). The PRET audit remains
at 0 errors, 2 pre-existing warnings, and 20 documented exceptions.
Provenance remains 1844/1844 mapped ranges supplied by compiled C; this
nonmatching reconstruction does not increase that count.

## MultiSio link library (0x080046B0..0x08004CC0)

The nine routines between the palette code and `SioGetPlayerId` are a variant
of the AGB SDK `MultiSio` library, now matching C in `src/multi_sio.c` (1,552
bytes). The identification rests on three ROM facts: the SDK `CpuClear`
idiom (a volatile zero word on the stack passed to `CpuSet` with
`0x05000000 | words`), the timer-3-paced parent with `0xFEFE` sync halfwords,
and the 32-byte packet with a four-byte header, 24 data bytes, and two spare
halfwords (the SDK's `MultiSioPacket`, including `OverRunCatch`). Unlike the
SDK, every routine reaches its state through the pointer at 0x03004014, now
`gMultiSioArea` (formerly `gLinkRuntime`; `gPrimaryRuntime` in
`ram_layout.json`). `RuntimeInitialize` places the 0x140-byte area at
`gRuntimeState + 8` and stores its address at +0x148; the ROM passes that
address in r0, so the C call now names the argument.

| Address | Routine | Role |
|---|---|---|
| 080046B0 | `MultiSioInit` | install and clear the area, multi-player mode, serial IRQ on |
| 08004758 | `MultiSioStop` | disable both IRQs, idle SIOCNT, clear the start flag |
| 080047AC | `MultiSioStart` | parent: timer IRQ; child: serial IRQ |
| 08004840 | `MultiSioStopTransfer` | role-aware counterpart of `MultiSioStart` |
| 080048C0 | `MultiSioMain` | detect/sync/running state machine, returns the status word |
| 080049F4 | `MultiSioSendDataSet` | build and checksum the next send packet (was `LinkBuildSendPacket`) |
| 08004A4C | `MultiSioRecvDataCheck` | rotate buffers, verify checksums, copy good packets |
| 08004B08 | `MultiSioBeginFrame` | parent starts an exchange; child counts idle frames |
| 08004BA4 | `MultiSioIntr` | serial IRQ: one halfword in and out per player |

Callers were renamed to match: the IRQ table entry at 0x08001630 is
`SerialIntr` (was `InitializeMainRuntime`); 0x08004E6C is
`RuntimeExchangeLinkData` (was `RuntimeReleaseField17C`; it calls
`MultiSioBeginFrame` and `MultiSioMain` into the receive records at +0x17C);
and the small accessors are `MultiSioGetType`/`MultiSioGetTypeU8` (type byte),
`MultiSioTestRecvSuccess`/`...U8` (+3), and `MultiSioGetStatus` (+0x130, the
former `RuntimeGetOptionalField130`). `RuntimeGetLinkActivityState` now reads
`status` through the typed area; all of these still match.

Source facts that completed the matches:

- **The packet type.** `LinkBuildSendPacket` had been deferred because natural
  C swapped its root and checksum registers. Declaring the buffer pointers as
  `struct MultiSioPacket *` and writing `packet->data` makes both the send
  routine and `MultiSioRecvDataCheck` match exactly; with `u16 *` buffers the
  receive check kept a 6-byte difference in where `packet + 2` was formed
  relative to the checksum narrowing.
- **One pointer for the swap and the loop.** The ROM keeps the receive-buffer
  swap temporary and the per-player packet pointer in r4. A single
  `struct MultiSioPacket *packet` used for both jobs reproduces that; a
  separate swap local moves the IME address and zero to r4/r3 (8 bytes off).
- **A 32-bit checksum accumulator** narrowed once at the comparison. A `u16`
  accumulator truncates inside the loop (116 bytes off).
- **SIOCNT as a non-volatile `SioMultiCnt` record.** The IRQ-enable clear is a
  byte read-modify-write of SIOCNT+1 with mask `~0x40`, which is the bitfield
  store `ifEnable = 0`. Writing SIOMLT_SEND through a *volatile* record view
  emits an extra `ldrh` before the store (22 bytes off); a separate
  `REG_SIOMLT_SEND` macro loads a second literal (81 off). The SDK accesses the
  record through an ordinary pointer, and that view matches every routine.
- **The SIOMULTI registers are copied as one `u64`** (`ldr`/`ldr`/`str`/`str`).
  A four-halfword struct copy emits `ldmia`/`stmia`.
- **`MultiSioMain`'s status word is one left-to-right OR chain** beginning
  with the parent bit:
  `(type == PARENT ? 0x80 : 0) | recvSuccess | connected << 8 | (hardError ?
  0x1000 : 0) | (id >= 2 ? 0x2000 : 0) | (syncCounter / 8) << 15`.
  agbcc distributes the first conditional over the two following terms (both
  arms recompute `recv | conn`), and turns the later ones into conditional
  ORs. Searched first: all 42 tree shapes of the six terms in the orders
  R-C-T-H-S-I and C-R-T-H-S-I, with `?:` and `(cond) << n` spellings (best 58
  bytes off, exact 308-byte size), an explicit `u32 *status` pointer
  (identical), and five statement forms with `flags` locals (71-82 off). The
  match came from also permuting the first three terms.
- The sync counter test is `if (syncCounter < 8) syncCounter++; else state =
  RUNNING;` (the ROM falls through to the increment).

`tests/test_multi_sio.py` maps anonymous pages at 0x03000000 and 0x04000000,
compiles the real source on the host, and checks initialization, a
send/receive checksum round trip (including a corrupted player), child
interrupt reception of a full exchange, the parent's frame start and
timer-paced send, child idle wake-up, every status bit, and start/stop
register effects.

## libgcc soft float and 64-bit helpers (0x08080D64..0x08082640)

The ROM links five objects from the `libgcc.a` that pret/agbcc builds:
`_muldi3.o` (0x08080D64), `fp-bit.o` (0x08080F0C, single-precision soft
float), `dp-bit.o` (0x08081858, double precision), `_lshrdi3.o`
(0x080825F4), and `_negdi2.o` (0x08082628). Linking each object at its ROM
address reproduced every byte except literal-pool references to the
function-local `static fp_number_type thenan` scratch values, which the ROM
places in IWRAM at 0x03004F40 (`fp-bit`, 16 bytes) and 0x03004F50 (`dp-bit`,
20 bytes) — immediately before newlib's 8-byte-aligned semihosting BSS at
0x03004F68.

Like newlib, these are now built from the original C. `src/libgcc/` holds
agbcc's unmodified `fp-bit-base.c`, `libgcc2.c`, and `longlong.h`, plus five
wrappers that reproduce agbcc's `libgcc/Makefile` recipe (`#define FLOAT` /
`FLOAT_BIT_ORDER_MISMATCH` for single precision, `FLOAT_BIT_ORDER_MISMATCH` /
`FLOAT_WORD_ORDER_MISMATCH` for double, `-DL_<name>` selections of
`libgcc2.c`), compiled by `old_agbcc -O2` with the `.align 2, 0` tail. The
rebuilt objects are byte-identical to agbcc's `libgcc.a` members, and
`ld_script.ld` now places their `.bss` at 0x03004F40 alongside
`syscalls.o`. This adds 6,052 bytes of compiled C (2,380 + 3,484 + 112 + 52 +
24). The absolute `.thumb_set` aliases for the double routines in
`asm/iwram_symbols.s` were removed because the objects now define them; the
`lib1thumb.asm` integer helpers (`__divsi3`, `__udivsi3`, `__modsi3`,
`__umodsi3`, `_call_via_rX`) were hand-written assembly in the original and
remain assembly.

Two findings fell out of naming the callers:

- `src/save.c` called 0x080815C0 directly. That is `__nesf2`: the save
  header's format version is the float `1.02` (bits 0x3F828F5C). The field is
  now `f32 format` and `ValidateSaveBlock` compares it with `!=`; agbcc emits
  the same `__nesf2` call and the ROM still matches. `f32`/`f64` were added to
  `include/gba/types.h`.
- `sub_080808E0` (inside an ARM routine) had been disassembled as the Thumb
  pair `str r7, [r7, r3]` / `b _08081026`. Its bytes are the ARM instruction
  `mov r5, #255` (0xE3A050FF); the branch "target" inside `__unpack_f` was an
  artifact and is now a raw word, like its neighbors.

`tests/test_libgcc.py` compiles the same wrappers on the host and compares
20,000 random cases of each single and double operation (add, subtract,
multiply, divide, compare, int conversion, extend/truncate) against host IEEE
arithmetic, converting doubles to the FPA's high-word-first layout, plus the
three 64-bit helpers.

## MultiSio player watchdog (0x08004CDC..0x08004D90)

The three-function range after the link library uses the tail of the
MultiSio area: halfword `missedFrames[2]` at +0x134 and byte
`lastRecvFlag[2]` at +0x13C (`unknown134` is now split accordingly).

`MultiSioGetHardError` (0x08004D74) and `MultiSioClearHardError`
(0x08004D80) had been emitted as raw `.4byte` words after the preceding
function's `bx`; they read and clear `hardError` and match in
`src/multi_sio.c`.

`MultiSioCheckPlayer` (0x08004CDC, 152 bytes) counts frames without a valid
packet from one player and returns 6 after 90 such frames, otherwise 1. The
asm label and its narrow wrapper (`MultiSioCheckPlayerU8`, formerly
`RuntimeGetByte4CDCU8`, now taking the player argument it already
forwarded) are renamed. It stays in assembly; the candidate in
`src/nonmatching/multi_sio_check_player.c` has the exact size and every
instruction except one: agbcc cross-jumps the `lastRecvFlag < bit` path's
`return 1` into the shared exit, while the ROM keeps its own
`movs r0, #1; b`. Source facts found on the way: the stored flag is loaded
before the bit is formed, so the bit expression is written inline in the
comparison; the comparison is unsigned while `flags >> player` is signed,
so the bit is `1u << player` with `flags` a `u8` (a `u32 flags` makes the
shift unsigned too); and the stored-flag address must be indexed directly
(a `u8 *last` local reassociates it as `(player + 0x13C) + area`).
Return-statement placements tried (explicit or fall-through returns in the
counter, set, and connected paths: eight combinations), a result variable
(moves the result through r1), and goto forms all failed to keep the
separate `return 1`.

## Hidden functions found by prologue scan (2026-11-27)

The generated assembly still hides whole functions in `.4byte` runs where
recursive descent never reached them (no direct `bl`, or only an indirect
caller). A scan for `push {..., lr}` halfwords (agbcc emits these only at
function entry) at addresses with no ELF symbol and no compiled-C range,
followed by a return before the next `push`, lists 84 candidates; about 30
are false positives inside data or mid-function. Five of the real ones
matched immediately:

| Address | Function | File |
|---|---|---|
| 080023D8 | `IsRectOffScreen` — centered rectangle entirely outside 240x160 | `src/geometry.c` |
| 0800A4B8 | `RuntimeActorPartGetFixed20And24` — integer halves of the part's 16.16 coordinates | `src/runtime_objects.c` |
| 08056AFC | `GameStateSetFlag26F8` — deck-flag setter, both arguments narrowed to s16 | `src/flags.c` |
| 08068268 | `CreateTask68268` — 28-byte main-manager task for `sub_0806828C` | `src/task_adapters.c` |
| 08070D40 | `GeneratedMapGetTransitionPosition` — reads `transitionX/Y` | `src/mapping.c` |

The actor-part getter needs its two loads routed through an `s32 value`:
the ROM sign-extends each halfword (`ldrsh`) before the halfword store,
which is what reading into an `int` and storing to `s16 *` means. A direct
`*first = *(s16 *)...` copy emits `ldrh` (24 bytes off), and `s32 *`
outputs emit word stores.

Not yet matched: 0x08001B64 (76 bytes) initializes the IWRAM block at
0x03002870 (later identified as the raster DMA state; see "HBlank raster
DMA" below). Written in the neighbors' `gIwramBase` style it differs only in
scheduling: the ROM materializes the zero for `+0x2871` before the
preceding `+0x2872` byte store. `u32`/`s8`/`u16` byte parameters, pointer
casts instead of indexing, and a zero local (88 bytes) did not reproduce
it; swapping the two stores fixes the zero but reverses the store order
(6 bytes off).

Second batch from the same scan, all matching:

- Six field-command task constructors with the `CreateFieldCommandTask`
  shape (create on a secondary-runtime manager, store arguments, add the
  script's pending-task count, run the callback once through
  `_call_via_rX`): `CreateTaskDCF8`, `CreateTaskE164`, `CreateTaskF2DC`,
  `CreateTaskF654`, `CreateTaskFFA8` (two macros in `task_constructors.c`
  for the seven- and four-argument shapes), and `CreateTaskE994`, whose
  manager is selected by its owner argument. The manager must be computed
  before the callback is assigned (otherwise the two literal loads swap).
  Byte fields come from full-width parameters truncated at the store: a
  `u8` parameter narrows on entry, while the ROM reads only the low byte
  of the stack slot (`add r1, sp, #36; ldrb`).
- `FieldActorClearFlagPair` (0x08017A74): byte +9 of a field actor holds
  two 2-bit fields (0x18, 0x60). The ROM loads the clear mask as `-97`/`-25`
  (QImode constants, the signature of a bitfield store); an
  `&= ~0x60` on a `u8` loads `159` instead. One failure exit at the end
  needs the nested-`if` form.
- `SpriteUiSetupForItem` (0x08019AA0): the only caller of
  `SpriteUiInitialize`, and it passes six arguments, so that prototype now
  has a trailing unused parameter (the callee's code is unchanged).

## newlib sprintf.c (0x08082748..0x080827C4)

The raw range between `memset` and `strcat` is newlib's `sprintf.c`:
`_sprintf_r` (0x08082748) and `sprintf` (0x08082784, formerly named
`siprintf`; it calls `vfprintf`, not the integer-only `vfiprintf`). The
unmodified file from pret/agbcc's `libc/stdio/` compiles with the existing
libc rule to all 124 bytes and is now `src/libc/sprintf.c`
(`LIBC_ADDR_sprintf`). `ScriptNativeFormatInteger`'s caller-side
declaration and its host-test mock were updated to the real name.

## Hidden-function attempts deferred (2026-11-27)

- 0x0805685C (88 bytes) counts the nonzero s16 entries at game-state
  +0x2E58 (at most 443 after the first) and 0x08056F04 (100 bytes) lists
  ids 1..443 whose `GameStateGetEntry2AE0` value is nonzero. Both use the
  `(s16)(i + 1)` strength-reduced counters, but the ROM enters each loop at
  its top-tested increment, while every `for`/`while`/`do` spelling tried
  (with the root pointer held in a local, as the ROM's per-pass
  dereference shows) either rotates the loop and duplicates the first test
  (108 bytes for the counter) or loses the 16.16 counter (68 bytes).
- 0x08056DA0 (92 bytes) adds a signed delta to the actor-part halfword at
  +0x64C (the field `GameStateGetPartField64C` reads) and wraps values above
  19 to 0. Local s32 copies of all three s16 parameters fix the entry
  narrowing; the remaining 8 bytes are which operand of
  `part * 104 + record` stays live (the ROM keeps the part offset). Five
  address spellings (incremental, indexed, array-of-s16) did not swap it
  without an integer cast of the pointer.
- 0x08002188 and 0x080021F0 copy the ARM routines at 0x08000204..0x08000228
  and 0x08000228..0x08000254 into a heap buffer, call them through
  `_call_via_r5`, and free the buffer. They need linker symbols at those
  ARM routine boundaries; the 0x08000190..0x080002CC region is currently
  mis-disassembled Thumb with no labels there, so it has to be re-split
  first.

## newlib libcfunc.c (0x08086920..0x08086948)

`abort`, `isatty` (returns 1), and `alarm` (empty) are newlib's ARM
`libc/arm/libcfunc.c`. With the libc rule's `ARM_RDI_MONITOR` definition,
`abort` is the AngelSWI `ReportException` call (`swi 0xAB` with reason 24
and `ADP_Stopped_RunTimeError`); the unmodified file compiles to all 40
bytes and is now `src/libc/libcfunc.c` (`LIBC_ADDR_libcfunc`). Its inline
asm is newlib's own, like `syscalls.c`; the PRET hint scan covers
top-level `src/*.c` and headers. The absolute `isatty` alias in
`asm/iwram_symbols.s` was removed. The `bx pc` stubs that follow
(0x080869A8..0x080869F4) are linker interworking veneers and stay assembly.

## Object motion tasks (0x0801B654..0x0801B95C)

The range around the already-matched `CreateObjectMotionTaskA/B` is one
family: four task callbacks that start `CreateInterpolationTask`
(0x08003AE4, still assembly; formerly `sub_08003AE4`) on their first pass
and copy its output into the object every pass, plus their constructors.
All eight now live in `src/object_motion.c` (`include/object_motion.h`);
the A/B constructors moved there from `task_constructors.c`, whose
untyped `CreateTask` declaration cannot express the callbacks.

| Address | Function | Moves |
|---|---|---|
| 0801B654 / 0801B6AC | `CreateObjectPathTaskA` / `ObjectPathTaskA` | +0x1D4 pair, jumps to the path start, mode 2 |
| 0801B72C / 0801B77C | `CreateObjectPathTaskB` / `ObjectPathTaskB` | +0x1D4 pair from where it is, mode 1 |
| 0801B7FC / 0801B83C | `CreateObjectMotionTaskA` / `ObjectMotionTaskA` | +0x1A, 32 frames, mode 2 |
| 0801B8AC / 0801B8EC | `CreateObjectMotionTaskB` / `ObjectMotionTaskB` | +0x2E, 16 frames, mode 0 |

`CreateInterpolationTask`'s eleven-argument prototype comes from these
call sites and its prologue: manager, delay, frames, mode, count, from, to,
out, queue, an unused word, and a done flag.

The key source fact is that the object's +0x1D4 pair is a union member. The
ROM reloads the object pointer from the task state after each store to the
pair (and, in the constructors, reloads the path pointer only after the
state stores). Plain `*(s16 *)(owner + 0x1D4)` stores let agbcc keep the
pointer in a register (19 bytes off in the callback, 23-51 in the
constructors). Compiling the plain form without strict aliasing also
reloads, which was used only as a diagnostic, not as a fix. Declaring
`union MotionObjectPosition { struct { s16 x, y; } axes; u32 packed; }` at
+0x1D4 gives exactly the ROM's reloads in all six functions, and the
constructors' chained assignment
`start[1] = object->position1D4.axes.y = path[1]` reproduces the rest.
`tests/test_object_motion.py` drives all eight functions with mocked task
creation and interpolation.

The same four pairs repeat at 0x0801D930..0x0801DC3C for the object's
+0x312 pair (`CreateObjectPathTaskC/D`, `ObjectPathTaskC/D`,
`CreateObjectMotionTaskC/D`, `ObjectMotionTaskC/D`), all with 16-frame
interpolation. `object_motion.c` now generates both families from one
macro per shape. The +0x312 pair needs a union as well, but agbcc's ARM ABI
aligns every aggregate to four bytes: a union placed at +0x312 lands at
+0x314 (both stores shift by two). The matching model is a union that
starts at +0x310 with an unknown halfword before the pair. The earlier
`u32 packed` view of the +0x1D4 union was replaced by `s16 coords[2]`; the
evidence requires a union, not a word member. The next pair
(0x0801DC3C/0x0801DC9C, a three-value interpolation into a sub-record at
+0x168) is a different shape and was not attempted.

## Script wait tasks (0x080053E4..0x08005530)

Two constructor/callback pairs after `InputWaitTask` now match in
`task_constructors.c`:

- `CreateTimedInputWaitTask` / `TimedInputWaitTask`: like
  `CreateInputWaitTask`, but the task also ends after a frame count
  (stored through `RuntimeReturnArgument`); zero frames completes at once,
  and a failed task creation returns 0x7FFF. It was `sub_080053E4`, reached
  from `ScriptNativeStartTask053E4`.
- `StartBitWait` / `BitWaitTask`: report one bit of a bitset and, when
  asked, keep the script waiting until the bit clears (the callback runs
  once immediately through `_call_via_r5`). It was `sub_08005498`, used by
  `ScriptNativeSetCrtFade` on the game-state buffer at +0x3F38.

Shapes that mattered: the constructor keeps `state = task + 32` live across
the second `RuntimeReturnArgument` call (as `CreateFieldCommandTask` does),
which moves the key mask into r8; the success return precedes the 0x7FFF
failure block (`goto done/failed`); the timed callback reads the countdown
as `task->data.framesLeft` but the key fields through a separate `data`
pointer; and the bit-wait constructor assigns its callback inside the
`CreateTask` argument so the manager literal loads first. Both callbacks
end with a two-byte zero tail.

## Deck names and character bounds (0x0800690C, 0x08006BE8)

- `GameStateSetDeckName` (0x0800690C) is the setter beside
  `GameStateSelectDeckPointer`: mode 1 or 2 copies a name to +0x12F0 or
  +0x12F2 and upper-cases it in place; `ScriptNativeSelectLayer` calls it.
  Each case keeps its own root address and field offset across the two
  calls, which the per-case `iwram`/`offset`/`root` locals reproduce.
- `BattleCharacterGetTranslatedBounds` (0x08006BE8, `hit_region.c`)
  translates one of a battle character definition's six `HitBounds` by
  signed 16-bit offsets. It needs the same spelling as its neighbor
  `HitBoundsTranslate`: the left/top fields go through an `s32 field` local
  (a direct `x + bounds->left` commutes the add), and the right/bottom edges
  update `x`/`y` in place.

Deferred: 0x080069B0 (72 bytes) sets a party record's next-level
threshold (`gCharacterGrowthThresholds[level + 1]`, or 99999 at level 99)
after `BattlePartyFindDefaultIndex` succeeds. `(u16)index == 0xFFFF`
reproduces the ROM's shifted comparison (a `(s16)` test uses `asr`/`-1`),
but the table lookup still swaps the base and index registers (6 bytes)
for direct, reversed, pointer, level-local, table-local, and struct-member
spellings. 0x08006E88 classifies a name as SYSTEM/EFFECT/CHR.NCD, but its
three strings are a second copy at 0x08086C34 inside the still-raw
0x08086B58 data region, which has to be carved into named strings first.

## Object task callback and peer record copy (0x0800B17C, 0x0800D1B4)

- `ObjectTaskB17C` (0x0800B17C, `task_adapters.c`) is the callback of the
  object task created at 0x0800B0B0 (still assembly): the payload is an
  `Object` followed by task words, and the callback steps it with
  `sub_080285E4(object, payload +0x50)` until `Object.flags` bit 0x10 is
  set, then calls `ObjectFreeAuxiliaryResources` and finishes. The
  constructor's literal now names it.
- `RuntimeCopyPeerRecord` (0x0800D1B4, `runtime_core.c`) copies the other
  player's 24-byte receive record (`RuntimeGetRecord17C(playerId == 0)`)
  into the buffer at secondary-runtime +0xED0 when enabled and
  `RuntimeReturnZero()` is zero.

Both matched on the first spelling and end with a two-byte zero tail.
`tests/test_runtime_small_tasks.py` covers them. The neighboring culling
check at 0x0800E518 (already documented in sprite-rendering.md) was
retried: separate `if` statements are required (an `||` pair folds into one
unsigned range compare), but no combination of `s16` parameters, shared
`iwram + offset` locals, and Y as `offset + 4` beat the existing candidate's
32-byte difference.

## Field-object record tasks (0x0800D924, 0x0800E444)

The 44-byte records at game state +0x610 (`GameStateGetRecord610`) are
field objects: `struct FieldObjectRecord` in `task_constructors.c` names a
1-bit active flag, a 2-bit visibility field (bits 5-6), 8.8 scales at
+0x14/+0x16, task busy bits at +0x1A, and a sprite pointer at +0x28.

- `FieldObjectReleaseTask` (0x0800D924, the callback of
  `StartPendingEffectB`) waits until an active object is idle, releases its
  sprite, clears the record, resets both scales to 1.0, and sets visibility
  to 3. The ROM's `ldrb r0; movs r1, #0x60; orrs r0, r1` is the bitfield
  store `visibility = 3`; a plain `flags |= 0x60` swaps the OR operands.
- `CreateFieldObjectBusyWaitTask` (0x0800E444, formerly `sub_0800E444`,
  called by `script_effect_native.c`) either reports one busy bit or
  creates a task that holds the script while the bit (or any bit, for -1)
  stays set. The `bit != -1` test comes first in the ROM's layout.

The same constructor exists for two more object collections:
`CreateRecord1190BusyWaitTask` (0x0800F898, busy bits at +0x12 of the
`GameStateGetRecord1190` records, task manager +0x60) and
`CreateRecord0B90BusyWaitTask` (0x08011340, +0x1A of the
`GameStateGetRecord0B90` records). All three now come from one
`CREATE_BUSY_WAIT_TASK` macro; their callbacks (`sub_0800F910`,
`sub_080113B8`) have the same shape and blocker as `sub_0800E4BC`.

Its callback, `sub_0800E4BC`, stays in assembly: when the masked busy bits
are zero, agbcc keeps that zero in a saved register and reuses it for the
later `*busy = 0` store, while the ROM materializes a fresh zero (one more
saved register and 45 bytes off). A conditional expression in the `if`
avoids the reuse but changes the branch layout (216 bytes); `s32`/`u16`
locals and declaration order did not change it.

## Field actor slot reset and hit-region wait (0x08015230, 0x080114B0)

- `FieldActorResetSlot` (0x08015230, 104 callers in the field actor
  update) clears one of the halfword slot timers at actor +0x194 and edits
  byte +0x2F of the slot's 72-byte record: bit 6 (`pending`) is cleared and
  bit 5 (`enabled`) is set from the argument. Modeling those bits as
  bitfields gives agbcc's combined read-modify-write exactly (`and -65`,
  `and -33`, `orr`); plain masking folds the two clears into one `and`.
- `HitRegionDisableWaitTask` (0x080114B0) is `CreateActorTask11484`'s
  callback: once the watched word becomes nonzero it disables every hit
  region, and on the 0x1000 stage it finishes (reporting -1 when the word
  is -2). The ROM keeps a redundant zero test before the 0x1000 compare,
  which is a `switch` with an empty `case 0`; an `if (stage != 0 &&
  stage == 0x1000)` drops it.

0x080105FC is a fourth busy-wait callback (effect slots, busy bits at +24)
with the same zero-reuse blocker; its constructor at 0x08010570 has an
extra leading test and was not attempted.

## Actor ARM UI and two task constructors (0x08019B7C, 0x0801A8BC, 0x0801C820)

- `SpriteUiSetupForActorArm` (0x08019B7C, `sprite_ui.c`) clears the ARM
  field of an actor part's default UI sprite (+0x64) to 0xFFFF and, when the
  ARM in another runtime actor's +0x352 field is positive, is not 262, and
  is accepted by `sub_08056774` for the part's +0x48 value, shows it.
  `sub_08056774`'s halfword result is tested as `(u16) != 0` (the ROM
  shifts it left 16 and compares with zero).
- `CreateTask1A8BC` and `CreateTask1C820` (`task_constructors.c`) create the
  large main-manager tasks handled by `sub_0801A91C` (0x6DC bytes, three
  halfwords at +0x6C4) and `sub_0801C870` (0xD48 bytes, a count at +0xD44
  seeded from the secondary runtime's +0xE50 word and clamped to at least
  3). The latter must write and re-test the task field directly; a count
  local swaps the literal load and the address add.

## VBlank interrupt handler (0x080010E8)

The second entry of the IRQ handler table at 0x080869E4 is `VBlankIntr`
(`simple_adapters.c`, beside `SerialIntr`). Each frame it runs
`sub_080783A0`, builds and exchanges the link packet while game-state
+0x425A says a link session is active, runs `sub_08001C14` with IWRAM
byte 0 (and `sub_080011C0` when byte 0 is set and byte 1 is clear), stores
`MultiSioCheckPlayerU8` for the peer in +0x425B (zero when not linked), and
calls `SoundIrqService`. The handler table's first three entries now name
`SerialIntr`, `VBlankIntr`, and `DisableDma1AndUpdateSound` instead of raw
addresses. As with `sub_080808E0`, the Thumb `b _0800110C` at 0x08000CDA
was half of an ARM word inside the interrupt entry code and is now raw
data.

Deferred, same session: the inventory counter adders at 0x08056B58
(+0x2768, refusing to raise a count whose total is already 99) and
0x08056E8C (+0x2AE0) add a delta to an s16 slot and clamp it to 0..99, and
0x08056BC4 returns a party member's equipped ARM to the +0x2768 counts.
The ROM reloads the game-state root pointer and the slot after every
store, which agbcc only does when the store may alias that pointer;
`GAME_STATE_BASE` expressions, a held root pointer, and widened locals all
forward the stored value instead (62-72 bytes off). A real game-state
structure, rather than byte offsets from the root, is the likely missing
type.

## HBlank raster DMA (0x08001C14)

The block at 0x03002870 is not dead: `VBlankIntr` calls `RasterDmaUpdate`
(0x08001C14) every frame. It stops DMA0 and, while the block's enable
byte is set, reprograms it from one of two source buffers (destination
word, count/2 with control 0xA2600000: enable, HBlank start, repeat,
destination reload), optionally flipping buffers. The ROM addresses the
fields as members at +0x2060.. of the `gIwramField0810` work area (the
literal is 0x03000810, not 0x03002870), so `include/iwram_work.h` now
defines `struct IwramWork0810` with the dialogue configuration at +0 (its
buffer table already reaches +0x205C) and `struct RasterDma` at +0x2060;
`InitializeDialogueRuntime` uses `gIwramField0810.dialogue` and still
matches. Holding `&gIwramField0810` in a local before the DMA0 stop puts
its literal load first, as in the ROM. The `Iwram*Field2870` accessors and
the 0x08001B64 initializer reach the same fields from `gIwramBase` instead;
the initializer remains 9 bytes off (`u32` flag, offset locals, and direct
`gIwramBase` expressions were also tried). `tests/test_raster_dma.py`
checks the DMA programming on a mapped I/O page.

## Sound IRQ mode and the interrupt handler table (0x080010BC, 0x08001A60)

`SoundSetIrqMode` (0x08001A60, `runtime_accessors.c`) stores the sound IRQ
mode byte at IWRAM +0x3FD6 and, with IME cleared, patches slot 2 of the
interrupt handler table whose pointer is at IWRAM +0x808. Mode 0 installs
`DisableDma1AndUpdateSound` and sets the timer 2 bit in IE; any other mode
installs a `bx lr` stub and clears that bit. It matched only with literal
offsets (`gIwramBase[0x3FD6]`). The `gSoundIrqModeOffset` symbol form,
used by `SoundGetIrqMode`, a held base pointer, a named mode pointer, and a
swapped branch order all came out 4 bytes off, with the offset in r1
instead of r3. See "A literal offset and an offset symbol allocate
differently" in AGBCC_CODEGEN.md.

The three `bx lr` stubs at 0x080010BC/C0/C4 are `IntrDummy`,
`IntrDummySlot3`, and `IntrDummySlot4` in `simple_adapters.c`, each with a
two-byte zero tail. The ROM table that seeds the handler table
(0x080869E0, now labelled `gIntrTableTemplate`, which the runtime
initializer `sub_0800163C` loads) holds `SerialIntr`, `VBlankIntr`,
`DisableDma1AndUpdateSound`, `IntrDummySlot3`, `IntrDummySlot4`,
`IntrDummy` twice, and six null words. Its last eight words had been
disassembled as a Thumb function `sub_080869F4`. They are now data with
symbol references, and the raw `0x080010C1`/`0x080010C5` words are names.
`include/interrupt.h` declares the handler type, the slot indexes, and the
handlers. `tests/test_sound_irq_mode.py` checks both modes on a mapped I/O
page and the template's handler names.

## Linear interpolation tasks (0x08003438..0x080036F0)

Four routines move a set of halfwords linearly over a number of frames:

- 0x08003438 `CreateDelayedLinearInterpolationTask(delay, frames, count,
  from, to, out, done)` (assembly, raw words, now labelled). With no delay
  it calls the next constructor directly. Otherwise it copies `from` to
  `out` and creates a 28-byte `DelayedLinearInterpolationTask` with `done`
  as its completion pointer.
- 0x080034C4 `DelayedLinearInterpolationTask` (C). It counts the delay
  down, then starts the interpolation with its own `done` word and finishes
  when that word is set.
- 0x08003548 `CreateLinearInterpolationTask(frames, count, from, to, out,
  done)` (assembly). With no frames it copies `to` to `out` and sets
  `*done`. Otherwise it creates a queue-3 task of `16 + 16 * count` bytes.
  The payload holds the 16-byte header, `count` 16.16 per-frame steps
  computed with `__divsi3`, and `count` 16.16 current values.
- 0x0800363C `LinearInterpolationTask` (C). Each frame it adds the steps
  and writes the integer parts to `out`. On the last frame it writes `to`
  exactly, then completes.

Both callbacks read task byte +0x0D signed and finish when it is nonzero.
The delayed one sets its child's byte to -1 if the child is still running.
The field is now `s8 cancel` in `struct EngineTask`; the other three
`movs r0, #255; strb r0, [r1, #13]` sites in `code_0000C0.s` are similar
delay wrappers. `LinearInterpolationTask` needs the guarded do-while
described in AGBCC_CODEGEN.md, and both loops use the documented
`i = (s16)(i + 1)` counter. `tests/test_interpolation.py` covers stepping,
truncation and the exact last frame, the delay, completion, and cancel
propagation.

Deferred: both constructors sign-extend their `s16` parameters into r0 and
then copy them to saved registers (see "A sign-extended parameter copied
out of r0" in AGBCC_CODEGEN.md). For 0x08003438, everything after the first
seven instructions already matches. Variants tried:

- every assignment of parameter versus `s32` local to the seven uses
  (compare, call arguments, stores, loop bound): 128 combinations, best 16
  bytes off;
- `s16` parameters, `s16` parameters with `s32` copies, `s32` parameters
  with `(s16)` copies, and `(s16)` casts at each use, for each of the three
  values: 64 combinations, best 22 bytes;
- later assignment, `int` copies, `(s16)` reassignment of `s32`
  parameters, and K&R definitions with and without a prototype.

0x08003548 has the same entry. It also zero-extends `count` from its saved
copy for the `state->count` store, and keeps a second sign-extended copy in
r2 live up to the task-size computation. The best attempt (an `s32` copy
everywhere except the zero-frame loop bound) is 100 bytes off.

### Color cycle (0x08003944, 0x080039E0)

`CreateColorCycleTask(frames, colors, unused, arg, count, done)`
(0x08003944) copies `count` halfwords into one heap array and the same
values rotated left by one entry into another, then creates a 32-byte
queue-3 task. Zero frames become one, and the third argument is never
read. `ColorCycleTask` (0x080039E0) runs a 255-to-0
`CreateLinearInterpolationTask` over `frames` frames. Every pass it calls
`sub_080807A8` with the IWRAM +0x3FD0 pointer, both arrays, `arg`, the
current weight, and `count`. When the blend ends it rotates both arrays
and starts the next blend in the same call. A cancel value of -2 also
writes -1 to the completion pointer, and any cancel frees both arrays.
`sub_080807A8` passes the +0x3FD0 pointer to `HeapAlloc`, so that "render
context" acts as a heap here. Nothing in the ROM calls or stores the
constructor's address (nor that of 0x08003438), so both look like
unreferenced code. Both functions matched once three things were in place:
`goto restart` rather than `for (;;)`, a local copy of the rotation bound,
and separate source/destination pointers set up source first (see
AGBCC_CODEGEN.md). The halfword of the literal at 0x08003940 that had been
disassembled as `sub_08003942: movs r0, r0` is a `.4byte` again.
`tests/test_interpolation.py` covers construction, the blend arguments,
rotation, and both cancel paths.

### Screen fade (0x08004460, 0x0800450C)

`CreateScreenFadeTask(frames, mode, color, mosaic, done)` (0x08004460) is
called from seven places in the assembly. Mode 0 fades from the current
levels of `SpriteRuntimeGetFields8C4` to 256. Mode 1 fades to 0, or to
0x1FF when `color` is 1. With `mosaic` set, the halfword at IWRAM +0x82A
(four packed 4-bit sizes, the REG_MOSAIC layout) also moves between 15 and
0. With zero frames, both the constructor and a cancelled task apply the
end state at once. `ScreenFadeTask` (0x0800450C) starts a three- or
four-value `CreateLinearInterpolationTask` and writes the current levels
every frame. Getting the +0x82A writes right took two forms:

- The immediate and cancel paths add the offset from a `u32` variable,
  like the archive render-context reads.
- The per-frame paths add it as a constant to an IWRAM base local, and
  build the packed value in a `u32` before the store. Writing
  `gIwramBase + 0x82A` directly folds into one 0x0300082A literal.

## Main scene loop (0x08006078)

`SceneTask` (`task_constructors.c`, created by `CreateSceneTask`) is the
top-level scene state machine. It first sets game-state +0x12EE to -1 and
clears the four `IwramSetFlags0810` modes. It then alternates between the
selection task from `CreateTask6C8F0`, whose nonzero result becomes the
scene mode at payload +0x54, and `CreateSceneModeTask` for that mode. Both
children report through the payload word at +0x48. Every pass increments
the game-state counter at +0x4240. It matched on the first attempt.
`tests/test_scene_task.py` walks the stage sequence.

## Actor and party-member record loaders (0x080085E8..0x08008968)

Four loaders now share real record types:

- `struct ActorRecord`: the 168-byte record from `RuntimeGetActorRecord`.
- `struct ActorPartRecord`: the 104-byte per-part slot from
  `RuntimeGetActorPartRecord`.
- `struct PartyMemberRecord`: the 84-byte game-state record at +0x35E0,
  in `game_state.h`.

Only the fields these functions touch are named.

- `RuntimeActorLoadPartRecord` (0x080085E8) copies six values, two
  two-byte names, and an 8-byte block from the part slot.
- `PartyMemberLoadDefinition` (0x08008740) resets a member from a
  `gBattleCharacterDefinitions` entry. The current/limit pairs both start
  at the base value, and members 1, 3 and 9 get +0x36 = 1, 2 and 23.
- `RuntimeActorLoadPartyMember` (0x080087EC, 13 callers) copies a member's
  twenty values into its actor/part slot, resets and shuffles them, and
  mirrors the member into the actor record.
- `RuntimeActorLoadDefinition` (0x080088E0) does the same straight from a
  definition.

See AGBCC_CODEGEN.md for the halfword "not found" test and why typed
members were needed.

`CpuCopy` is `(destination, source, size)`: it loads through r1 and
stores through r0. `game_state_records.c` had declared the parameters the
other way round, so `GameStateCopyRecord` was documented as copying *out
of* the actor/part table. It copies the caller's 40 bytes *into* the
entry. The prototype, the parameter name, and the doc comment are fixed,
with no code change, and the function now has one prototype in
`game_state.h` instead of a local one in `mapping.c`.
`tests/test_actor_records.py` checks the record sizes and offsets and all
four loaders.

## Battle start, local actor publishing, and actor flag waits

- `StartBattle` (0x08008968) is the `BtlStart` script command's
  implementation; `ScriptNativeCall08968` is now `ScriptNativeBattleStart`.
  It sets runtime mode 1 and loads `gBattleRuntimePresetB`/`A` into
  sprite-runtime blocks 30/31. It sets every part of actors 0 and 1 to 5 at
  +0x656 and clears the 2 KiB IWRAM buffers 2 and 3. It also clears a
  bitfield (`struct Record1190Flags.refresh`, 0x04 of byte 1) in records 2
  and 3 at game state +0x1190; clearing a bitfield is what produces the
  ROM's `movs #5; negs` mask. `ScriptNativeResetFieldScene` is the `BtlEnd`
  command, which undoes this, and is now `ScriptNativeBattleEnd`.
- `RuntimePublishLocalActorRecord` (0x0800D130, `runtime_core.c`) runs
  after `RuntimeCopyPeerRecord(1)`. It packs the local player's actor (the
  integer coordinates, actor bytes +0x36 & 7 and +0x38 & 3, and +0x37
  unmasked) into `struct LinkActorRecord` in the +0xEB8 staging buffer, then
  copies it over the current history entry. Explicit masks on +0x36 and
  +0x38 alone match. Masking +0x37 too, or reading all three as bitfields,
  does not.
- `CreateActorFlagWaitTask` (0x0800EFB0) and `ActorFlagWaitTask`
  (0x0800F040, `task_adapters.c`) implement script command `PccSync`
  (`ScriptNativeFieldEffectQuery` is now `ScriptNativePccSync`). With
  `wait` zero the constructor writes the actor record's +0x14 bit to the
  result. Otherwise it creates a task on that actor's task manager
  (`gSecondaryRuntime + actor * 32`), runs it once, and adds a pending
  script task. The task reports busy until the bit (or, for bit -1, every
  bit) clears.

`struct ActorRecord` gained +0x14, the two 16.16 coordinate pairs at
+0x18..+0x27, and the bytes +0x36..+0x38. `tests/test_battle_runtime.py`
covers all three pieces.

## Busy-wait callbacks, effect slots, object move, recover, battle reset

- The three busy-wait callbacks deferred earlier (`sub_0800E4BC`,
  `sub_0800F910`, `sub_080113B8`; see the busy-wait section above) now
  match. They are `FieldObjectBusyWaitTask`, `Record1190BusyWaitTask` and
  `Record0B90BusyWaitTask`, generated by `BUSY_WAIT_TASK` in
  `task_constructors.c`. The blocker was the known-zero store described in
  AGBCC_CODEGEN.md. Testing each case separately and jumping to a shared
  `done:` label fixes it. The macro must also take a pointer to the payload
  struct: with `task->state.field` accesses agbcc folds every offset into
  the task pointer (4 bytes shorter).
- `EffectSlotReleaseTask` (0x0800FCC8) and `EffectSlotReleaseAllTask`
  (0x0800FD70) free and reset the 32-byte effect slots at game state
  +0x413C, now `struct EffectSlot` in `runtime_accessors.h`. They wait while
  a slot's task count is nonzero. Both loop forms of the release-all walk
  match, and the up-counting one is used.
- `CreateObjectMoveToTargetTask`/`ObjectMoveToTargetTask` (0x08016460,
  0x08016494, `object_motion.c`) move an object's integer coordinates to
  the game-state point at +0x424C/+0x4250 over 64 frames. The constructor's
  third argument is unused, and nothing calls the constructor. The literal
  at 0x0801645C, split by a bogus `sub_0801645E` label, is now
  `.4byte gSecondaryRuntime`.
- `RuntimeActorRecover` (0x08016878, five callers) raises an actor's +0x4A
  value up to its +0x4C limit and reports the change through
  `sub_080238CC`.
- `FieldActorResetBattleState` (0x0801953C, `map_field.c`) clears field
  actor bytes and resets the actor's first three slots.
  `struct FieldActorSlots` gained the actor/part ids at +0x168 and the
  fields at +0x18E and +0x24C.

`tests/test_wait_and_slot_tasks.py` covers all of them.


Deferred, same batch:

- `sub_08009F04` and `sub_08009F44` set and clear the 1672-byte actor's
  fields at +0x350, +0x351, +0x352 and +0x354. The ROM keeps one zero (and
  `&gSecondaryRuntime`) in registers across the stores; in `sub_08009F04`
  the zero is even materialized first, in a callee-saved register. Byte
  offsets, the `ACTOR_SET_*` accessor statement order (base, then
  `actor *= 1672`, then the field offset), and a separate `offset` local all
  rematerialize 0 per store. The best attempt is 36 bytes off, and 12 bytes
  too long.
- `sub_08056E3C` returns `&slot->values[index]`. The slot is the 104-byte
  part slot of the actor/part table at game state +0x423C, and the values
  are 20 s16 at +0x28. Delaying the table-pointer load until after the
  actor offset (as the ROM does) reached 25 bytes off. The remaining
  difference is which registers hold the narrowed actor and part:
  initialized `s32` copies, assignment statements, and in-place `(s16)` on
  `s32` parameters were all tried.

# What agbcc does, and why your C didn't match

Related load-bearing docs: [PRET_STANDARDS.md](PRET_STANDARDS.md) defines
what counts as an acceptable match, [COMPILER_HINT_CLEANUP.md](COMPILER_HINT_CLEANUP.md)
records hint-removal findings, [PRET_AUDIT.md](PRET_AUDIT.md) tracks the
current audit state, [decompilation-notes.md](decompilation-notes.md) keeps
per-function history, [SCORE_METRIC_CRITERIA.md](SCORE_METRIC_CRITERIA.md)
explains how this work is judged, and [AGENT_ENVIRONMENT.md](AGENT_ENVIRONMENT.md)
describes how the documentation funnel fits together.

Matching a function is a search over C spellings that mean the same thing but
compile differently. Guessing is slow. This is what the compiler actually does,
read out of its own source and confirmed by experiment, so the search can start
from a prediction instead of from scratch.

The compiler is **GNU C 2.9-arm-000512 (thumb-elf)**, driven as the Makefile
drives it: `-mthumb-interwork -O2 -fhex-asm`. Two files
(`sound_m4a.c`, `sound_cgb_update.c`) use the older `old_agbcc` snapshot.

Source: <https://github.com/pret/agbcc>. The Thumb machine description is
`gcc/thumb.md`; the rules below cite the pattern they come from.

Check any claim here yourself:

    python3 tools/agbcc_probe.py --types -f myFunc snippet.c
    python3 tools/agbcc_probe.py --types --diff shapeA.c shapeB.c
    python3 tools/agbcc_probe.py --types --bytes --diff -f myFunc shapeA.c shapeB.c

## Signed byte loads: `ldrsb` or `ldrb`+`lsl`+`asr`

This one costs the most time, because it looks like evidence that a different
compiler built that part of the ROM. It isn't. Both forms come out of the same
pattern, and **which one you get depends on register allocation, not on how you
write the load.**

From `*extendqisi2_insn` in `gcc/thumb.md`, for a signed byte read through a
memory reference:

| address form | condition | emitted |
|---|---|---|
| `[reg, reg]` | — | `ldrsb %0, [%1, %2]` |
| `[reg, const]` | destination register **is** the base register | `ldrb %0,[%1,%2]` + `lsl #24` + `asr #24` |
| `[reg, const]` | destination differs from base | `mov %0, %2` + `ldrsb %0, [%1, %0]` |
| `[reg]` | destination **is** the base | `ldrb %0,[%0,#0]` + `lsl #24` + `asr #24` |

So the three-instruction shift form appears **exactly when the compiler reuses
the base register as the destination**. Confirmed:

    s32 f(u8 *p, s32 i) { return *(s8 *)(p + i); }
    -> add r0,r0,r1 / ldrb r0,[r0,#0] / lsl r0,r0,#24 / asr r0,r0,#24

`p` is in r0 and the return value is in r0, so base and destination coincide.
Keep the base alive past the load and the same source line changes form:

    s32 f(u8 *p, s32 i) { s32 v = *(s8 *)(p + i); use(v, p); return v; }
    -> mov r4,#0 / ldrsb r4,[r1,r4]

**What to do:** if the ROM has `ldrb`+`lsl #24`+`asr #24` and you are getting
`ldrsb`, arrange for the destination to be the base register — typically by
letting the pointer die at the load. If the ROM has `ldrsb` and you are getting
the shifts, keep the base register live afterwards, or route the result through
a different variable. Do not reach for a forced register, and do not conclude
the function needs a different compiler.

If the value is already in a register rather than in memory, `extendqisi2`
always expands to `lsl #24` / `asr #24`; there is no register-to-register
`ldrsb` to reach.

## Signed halfword loads

`extendhisi2` is shaped the same way, with shifts of 16 instead of 24, and the
same "already in a register means shifts" rule. In practice `ldrsh` appears more
readily than `ldrsb`:

    s32 f(u8 *p, s32 i) { return *(s16 *)(p + i); }
    -> add r0,r0,r1 / mov r1,#0 / ldrsh r0,[r0,r1]

Note the `mov rN,#0` that materialises a zero index: Thumb's signed loads only
have a register-offset form, so a zero offset still costs a register.

## Argument narrowing depends on the surrounding layout

Earlier probes of `CreateFieldEventTask` compared in-place casts, `s16`
parameters, and copying an argument to a local before casting. They produced
different scratch registers and sign/zero-extension instructions. Those were
observations about particular candidates, not rules that `s16` parameters
always zero-extend or that copy-then-cast is the only matching form.

The recovered function at 0x08061EA8 now matches with `s16` parameters and
ordinary `s32` locals assigned from them, without redundant casts. The key
structural correction was representing the payload **after** the 32-byte
`EngineTask` header instead of treating the entire task as the payload.
The compiler then retains the same base pointers and live values as the ROM.

One remaining byte difference exposed a real layout error: the final signed
halfword is at task offset **0xB2**, not 0xB4. Its payload offset is 0x92,
and the preceding gap is 12 bytes. Correcting that gap completed the match
with both compiler snapshots; the normal agbcc configuration is retained.
See `src/map_field.c` and `include/map_events.h`.

When narrowing differs, check the actual field offsets and pointer bases as
well as the local types. A register-allocation mismatch can conceal an
incorrect reconstruction of the structure.

## Aggregate return types can reveal a hidden result pointer

Do not infer a function's prototype from its first visible register use
without checking whether its return type uses the structure-return ABI. In
this agbcc snapshot, the historical [`arm_return_in_memory`](https://github.com/pret/agbcc/blob/master/gcc_arm/config/arm/arm.c)
rule returns aggregates larger than one word through caller-provided memory.
A record of at most one word can still use memory when it has more than one
non-bit-field member; a one-field record can return in r0. The target header
[`arm.h`'s APCS argument rules](https://github.com/pret/agbcc/blob/master/gcc_arm/config/arm/arm.h)
place the hidden result address in r0, so explicit arguments shift by one word
for such functions. This makes a four-byte result buffer in r0, followed by
the first explicit argument in r1, a useful prototype clue.

**Probe confirmation:** `OneWord { u32 x; }` returned in r0 with no result
store. `TwoHalf { u16 x; u16 y; }`, despite also being four bytes, received a
result pointer in r0, combined the members, and stored through it; its two
explicit arguments arrived in r1 and r2. A two-word record likewise used the
hidden pointer. Both `agbcc` and `old_agbcc` emitted the same instructions for
these examples. These cases were checked with `tools/agbcc_probe.py` against
the bundled compilers; they are not a claim about modern GCC or another ARM
ABI. For an unfamiliar aggregate shape, inspect its fields and probe it before
reconstructing the caller's argument list.

## Recognize `_call_via_rX` as an indirect-call veneer

An instruction such as `bl _call_via_r2` is the compiler's normal Thumb
indirect-call sequence under this project's `-mthumb-interwork` flags; it is
not evidence of a game routine at that symbol. The historical
[`thumb.md` call pattern](https://github.com/pret/agbcc/blob/master/gcc/thumb.md)
emits `bl _call_via_%0` for an indirect target. The interworking note explains
why ([`README-interworking`](https://github.com/pret/agbcc/blob/master/gcc_arm/config/arm/README-interworking)):
Thumb `bl` establishes a Thumb return address in `lr`, then the
[`_call_via_rX` helper in `lib1funcs.asm`](https://github.com/pret/agbcc/blob/master/gcc_arm/config/arm/lib1funcs.asm)
uses `bx rX` to branch through the function pointer. `bx` reads the pointer's
low bit to select Thumb or ARM state; linker-marked Thumb function addresses
carry that bit. When the caller saved `lr`, the return often pops it into a
low register and returns with `bx` through that register.

**Probe confirmation:** a typed `int (*fn)(int)` parameter compiled to
`bl _call_via_r2`, followed by `pop {r1}; bx r1`, under both bundled
compilers. The register varies with allocation, so read the suffix as the
actual target register rather than expecting r0. If a raw disassembly has a
BL to one of these helper names, classify it as a runtime veneer and continue
following the function pointer value to recover the real callee.

## Addition: which operand becomes `rn`

`addsi3` declares operand 1 commutative (the `%` in its constraint string
`"%0,0,l,*0,*0,!k,!k"`). The allocator is therefore free to swap the two
operands, and **source order does not reliably decide which value lands in
which register.**

The three-register alternative `add %0, %1, %2` is only selected when neither
operand can be made to share the destination; the common alternatives are the
two-operand `add %0, %0, %2` forms.

In the tested `SpriteResourceFindGroup` candidates, the ROM computes a scaled
index first (into r0), loads a base second (r1), then adds `add r0, r1, r0` —
base as `rn`. Writing `offset + base` gets the evaluation order right and the
add operands backwards; writing `base + offset` fixes the add and swaps the
registers. Those expressions did not reach the required combination. This
does not prove that no ordinary C reconstruction can match; local types,
lifetimes, and control flow remain possible causes. Keep unsuccessful
reconstructions nonmatching rather than treating a pin as a completed match.

When one operand is genuinely the value being updated, make that relationship
visible rather than constructing a third result pointer. The old_agbcc newlib
`_Bfree` implementation demonstrates the difference:

```c
key = node->key;
buckets = table->buckets;
key <<= 2;
key += (u32)buckets;
```

This keeps `key` as the add destination and emits `add r0, r0, r1`, matching
the ROM. Advancing `buckets` by `key` emits the commuted
`add r1, r1, r0`. This does not override the allocator; it describes which
source value continues to exist after the addition.

## Alias modeling can explain apparently missing reloads

agbcc applies C type-based alias assumptions. If two writes are expressed
through unrelated pointer types, it may forward a previously stored value or
reuse a computed address because the intervening write is not allowed to
change it. `CreateRuntimeTask69DB4` (0x08069DB4) exposed this at two child-task
fields around a write to its parent work block.

The matching reconstruction uses one partial union type with parent and child
views. The parent-state store can therefore alias the child's stored-parent
field, so the compiler reloads that field and materializes the child's
`0x11CC` and `0x11D0` offsets independently, exactly as the ROM does. This is
preferable to `volatile`, which would claim asynchronous mutation and can add
too many accesses. It is also preferable to an empty compiler barrier.

Only introduce a shared union or common structure when caller and layout
analysis supports that memory model. A fabricated alias solely to obtain an
instruction sequence is not evidence of the original program and must remain
nonmatching.

## Bitwise OR and AND: distinguish observations from allocator rules

`iorsi3` has the same commutative-operand ambiguity as `addsi3` (see
"Addition" above): for `*(u16 *)p |= CONST;` written through a bare scalar
pointer, agbcc is free to put the loaded field value or the constructed
constant in either scratch register, and source order does not decide which.
`IwramSetFlags0810` at 0x08006ADC initially exposed this problem: the scalar
pointer form put the loaded word in r1 and copied the bit from r3 to r2, while
the ROM loads the word into r2 and copies the bit from r3 to r1.

That mismatch was a missing type, not an unsteerable allocator tie. Modeling
IWRAM +0x810 as a one-field `struct IwramFlags0810` and applying the same
compound assignment through its `value` member emits the ROM sequence exactly
in all four switch arms. Member access changes the RTL lifetime enough for the
ordinary allocator to choose the original registers, without named temporary
values, a forced register, or a volatile qualifier. When a scalar access has a
stubborn commutative-operand swap, test the recovered record type before
classifying it as a compiler limitation.

The asymmetry worth remembering: `*(u16 *)p &= CONST;` written the same
bare-literal way, in the *same function*, reproduced the ROM in that trial.
This observation does not establish a general difference in operand ties:
Thumb register AND and OR both update a destination operand. Inspect the
machine-description alternative and generated code for the actual case
before attributing a mismatch to a general allocator rule.

Naming either OR operand as a local changed the allocation but also caused
undesired switch-tail merging in the earlier trials. The record-member form is
the useful solution because it preserves the original control-flow shape.

## Copies that the tested expressions did not retain

Where the ROM keeps a value in one register and a modified copy in another,
agbcc will coalesce the two if the original is dead after the branch. In
`SpriteFixed8Multiply` the ROM has:

    muls r0, r1
    adds r1, r0, #0     @ the copy
    cmp  r0, #0
    bge  .L
    adds r1, #255

`product` is not read after the compare, so every spelling tried — two locals
in either declaration order, `if`/`else` assignment, a ternary, reusing a
parameter, splitting the final shifts — put both in r0. A live range that
genuinely extends past the modification is what forces the copy; if the
original source had one, it is not visible in the result.

## Compare a derived index without overwriting the lookup index

`NfpGetEntrySizeByName` (0x0807AD4C) formerly pinned its directory index to
`r4`. Removing the pin alone swapped several registers throughout the
function. Keeping the index unchanged and expressing the next-entry test
directly fixed the allocation with the existing compiler flags:

```c
/* index has already been checked for a failed lookup. */
if ((u32)index + 1 >= NfpGetEntryCount(handle))
```

This replaces `index++;` followed by the comparison. No later statement
needs the incremented index. The generated instructions and the linked ROM
are unchanged, while the local now retains its original meaning. When a
pin seems necessary, check whether one local is being reused for a derived
value that could instead be expressed at its use site.

## Signed-halfword narrowing can look like fixed-point iteration

`CreateEncounterResetTask` (0x0806EFCC) clears flag indices zero through
three. Its ROM loop keeps `0x10000`, `0x20000`, and so on in `r4`, copies the
value to `r0`, advances `r4` by `0x10000`, and arithmetic-shifts `r0` right by
16 before the comparison. This initially looks like a fixed-point counter,
but the called routine receives the ordinary indices 0, 1, 2, and 3.

The source operation agbcc is representing is a signed-halfword narrowing on
the loop update:

```c
for (i = 0; i <= LAST_FLAG; i = (s16)(i + 1))
    RuntimeSetFlagC0(i, FALSE);
```

Writing `s16 i` is not equivalent for code generation: agbcc repeatedly
extends the low halfword and emits a different loop. Writing a plain `s32 i`
also loses the narrowing and emits an ordinary increment. With the explicit
assignment conversion, agbcc strength-reduces the recurrence into the ROM's
high-halfword representation. The odd-looking machine code is therefore a
type-width clue, not evidence of hand-written assembly or a fixed-point API.

## Alignment padding is plain C, not inline assembly

A trailing zero halfword belongs in the project's existing idiom:

    AT("00005848") const u8 CreateSoundPlayerIdleWaitTail[2] = {0};

not in `asm(".section .rom.ADDR,\"ax\",%progbits\n.space 2, 0\n");`. Without it
the assembler pads a code section with `0x46C0` (a Thumb `nop`) and the two
bytes mismatch.

Write each tail **immediately after its own function**. Collecting them in a
block at the end of the file produces `Error: changed section attributes for
.rom.ADDR`, because the assembler reopens a section it had emitted as code and
finds read-only data flags instead.

## Initialize an index before loading a moving pointer

`ScriptFrameReleasePools` (0x0807EC58) shows that declaration order can be
the final difference in a nested loop. The ROM clears the element index
before loading the pointer array. This ordinary C shape reproduces that order:

    u32 index = 0;
    void **element = entry->data;
    for (; index < entry->count; index++, element++) {
        if (*element)
            HeapFree(heap, *element);
    }

Declaring and initializing `element` first reverses the two instructions and
causes a four-byte mismatch. No register pinning is needed; the source-level
initialization and moving-pointer loop are sufficient.

## Some loops really use a 16.16 induction counter

The repeated `mov rN,#128; lsl rN,#9` sequence is not always compiler noise.
`CountPmbDeckEntryCopies` (0x080569B0) keeps its eight-pass loop counter in
16.16 form, copies the current fixed value before adding `1 << 16`, advances a
separate table pointer, and compares the copied value after shifting it right.
Writing that recovered algorithm directly produces the ROM bytes without a
register declaration:

```c
fixedIndex = 1 << 16;
do {
    /* process the current table entry */
    index = fixedIndex;
    fixedIndex += 1 << 16;
    entry++;
} while ((index >> 16) <= (s32)ARRAY_COUNT(table) - 1);
```

A conventional integer `for` loop is equivalent for this fixed trip count,
but agbcc compiles it as a countdown and cannot match this ROM shape. Preserve
the fixed-point form when the instructions and neighboring functions show it;
do not introduce it solely to steer registers.

## Where a pool address is materialised

A global's address and the load through it can be scheduled apart: the ROM
often keeps the pool address in a register across other work and dereferences
it later. Two things control this, and both are source-level.

**Hold the address, not the value.** Writing `u8 **root = &gRuntimeState;`
and dereferencing at the point of use gives `ldr r2, pool` early and
`ldr r0, [r2]` late. Reading the pointer straight into a local
(`u8 *base = RUNTIME_ROOT;`) emits both loads together, and referencing the
global inline emits both at the point of use.

**Assign the root after the first statement that uses the index.** The pool
load lands where the assignment sits relative to the surrounding arithmetic.
`RuntimeGetRecord17C` (0x08004FF0) needs it after the parameter's narrowing:

    s32 narrowed = index;      /* lsl #16 / asr #16 */
    u8 **root;
    u32 offset;
    root = &gRuntimeState;     /* ldr r2, pool lands here */
    offset = narrowed * 24 + 380;
    return *root + offset;

Declaring and initialising `root` first hoists the pool load above the
narrowing; computing `offset` before assigning `root` sinks it below the
shifts. Only the spelling above puts it between them, as the ROM has.

This does **not** resolve the record-getter family below, whose remaining
difference is register pressure rather than scheduling.

## Method notes

- **A single-file probe doesn't know the project's `.set` symbols.**
  `gIwramBase`, `gMapGenerationRootOffset`, and the rest of
  `asm/iwram_symbols.s` are absolute `.set` constants, not real addresses in
  a section. When both operands of a sum are that kind of symbol, `as` can
  fold `gIwramBase + gMapGenerationRootOffset` into one relocatable literal
  pool word at assemble time -- collapsing what the ROM writes as two
  separate loads and an `adds` into a single `ldr`. A probe or single-.o test
  that leaves these `extern` and undefined won't see that folding (the
  symbols simply stay unresolved, so `as` can't fold them), and will report a
  false match for C that turns out to change the real build's byte count.
  Confirmed on `GameStateSelectDeckPointer` (0x0800696C): a direct
  `gIwramBase + (u32)gMapGenerationRootOffset` inline matched in isolation
  but changed the linked size in the real build; splitting the sum across
  two locals first (`u8 *iwram = gIwramBase; u32 offset = (u32)...; return
  *(u8 **)(iwram + offset) + ...;`, the same shape `GAME_STATE_BASE` in
  runtime_accessors.c already uses) reproduced the ROM's unfolded form in
  both places. When a function touches one of these symbols, confirm with a
  real `make && make compare` before trusting an isolated probe.
- Iterate against a single translation unit, not the ROM. `cpp` + `agbcc` +
  `as` on one file takes about a second; a full `make && make compare` takes a
  minute and a half. See `docs/PRET_STANDARDS.md` §8a.
- Compare **machine code**, not the compiler's assembly text. Inline asm emits
  `.code 16` directives that vanish when you remove it, so identical
  instructions can read as a difference; and some instructions have more than
  one valid textual spelling for the identical encoding, or -- the opposite
  mistake -- an operand-order swap that looks like harmless commutativity in
  the text (`adds r0, r0, r1` vs `adds r0, r1, r0`) but is a genuinely
  different encoding (`0x1840` vs `0x1808`). `tools/drop_register_hints.py`
  assembles and diffs `objdump` output for this reason; `agbcc_probe.py
  --bytes` does the same for one-off single-file probes, and should be used
  in place of the default text mode whenever a match/mismatch call is about
  to be trusted for a real decision, not just a rough first look.
- `make compare` stays the final authority. Everything above is a way to spend
  fewer of those minute-and-a-half runs.
- A branch or assignment that is unreachable for every valid input is not an
  acceptable way to inhibit code motion. During `ScriptNativePmbDeckMake`
  work, a redundant `if (index < 0)` after a completed nonnegative countdown
  happened to stop agbcc from hoisting a later array pointer and produced the
  target bytes. The condition communicated no game behavior and existed only
  to steer optimization, so it was rejected under `PRET_STANDARDS.md` even
  though the machine code matched. Treat such probes as evidence about the
  missing source lifetime or type, never as production source.
- **Fixed-size cursor copies can reveal the original source better than a
  struct assignment.** `RuntimeHistoryPush` (0x08004E88) copies a 24-byte
  record as six consecutive word assignments through advancing source and
  destination cursors. agbcc emits the ROM's one-register `ldmia`/`stmia`
  sequence, including its reuse of the original source base for word one.
  Writing the equivalent aggregate assignment emits two three-register block
  transfers instead. When the ROM has a short unrolled copy, recover the
  element type and cursor lifetime before assuming the source used `memcpy`
  or whole-struct assignment; keep the fixed count named in the record layout.
- **A shared return value can keep a real register live across the branches.**
  `FieldActorUpdateDirectionFromInput` (0x08017D48) starts its result at one,
  clears it only when no direction is held, and reaches one common return. The
  ROM uses r9 for the one-valued facing update as well as the eventual return.
  Returning separately from each branch lets agbcc substitute branch-local
  constants and changes the block layout; an ordinary `goto done` shape keeps
  the value live through the common epilogue. A separate direction-code
  temporary instead swaps the result and auxiliary pointer allocations. Model
  the observed value lifetime before adding locals that merely name a constant.
- **A fixed structure assignment only stays inline within the Thumb block-move
  limit.** The historical [`movstrqi` expansion in `gcc/thumb.md`](https://github.com/pret/agbcc/blob/master/gcc/thumb.md)
  accepts a constant byte count divisible by four, up to 48 bytes, before
  handing the move to `thumb_expand_movstrqi`. The `movmem8b` and `movmem12b`
  patterns provide the eight- and twelve-byte word-transfer chunks. In probe
  assignments of 8, 12, 24, and 48 bytes, the compilers emitted inline loads
  and stores; the 12-byte and larger cases used repeated `ldmia`/`stmia`
  chunks. A 52-byte assignment called `memcpy`. `agbcc` and `old_agbcc`
  agreed on those tested sizes. Treat this as a code-shape bound, not proof
  that a ROM's inline copy came from aggregate assignment: the cursor-based
  source form described above can select a different transfer shape. Probe
  the exact size and alignment when a copy boundary matters.
- **Distinguish an accumulator's initial value from its signed delta.** In
  `CreatePaletteInterpolationTask` (0x0800382C), the 8.24 accumulator starts
  at `+1.0`, while the step is `-1.0 / frameCount`. Reusing the positive
  initializer in the division produced plausible code but the wrong
  transition. Writing `-PALETTE_BLEND_ONE / state->remainingFrames` exposes
  both the signed behavior and the original state reload; agbcc then emits
  the ROM's `0xFF000000` numerator and exact `ldrsh`/division sequence.
- **Verify the bytes used for section alignment.** Thumb code only needs
  two-byte alignment, but the next ROM object can require a four-byte start.
  GNU `as` fills that gap in an executable section with `0x46C0` (a Thumb
  `nop`), while this ROM sometimes contains `0x0000`. In
  `CreatePaletteSequenceTask` (0x080041E0), the constructor itself matched
  exactly but the complete ROM differed at 0x08004266 until the verified
  two-byte zero tail was represented as data in the same placed section.
  Treat those bytes as an explicit object only after checking the base ROM;
  do not add tails merely to make section sizes line up.
- **A hidden BL can straddle two raw words.** When an unlabelled caller was
  emitted as `.4byte` data, a Thumb call beginning at an address congruent to
  two modulo four occupies the upper halfword of one directive and the lower
  halfword of the next. To make that caller shiftable, preserve the ordinary
  halfword on each side and replace the middle pair with `bl Symbol`; do not
  leave the old encoded displacement in place. The callers of
  `RuntimeSetBufferEEAName`, `CreateTask51E84`, and `CreateTaskB478` all had
  this shape. A full ROM comparison verifies both the split and relocation.
- An absolute linker symbol and a named numeric layout offset are not always
  interchangeable to agbcc. `GameStateGetResourceCounter` needs the IWRAM base
  and the fixed root-slot offset `0x3FDC` loaded as two values before they are
  added. Writing the offset as the address of the linker symbol
  `gMapGenerationRootOffset` gave the right literals but assigned the root and
  counter offsets to r3/r4; holding the named numeric offset in a local gives
  the ROM's r4/r3 allocation. Writing `gIwramBase + 0x3FDC` directly is also
  wrong because the compiler folds it to a single relocated pool value. Keep
  fixed RAM-layout offsets centralized and named, and preserve the separate
  locals when the ROM separately materializes the base and offset.
- **A preserved argument register can reveal both the pointed-to type and the
  spelling of a layout offset.** `ScriptNativeQueryModeResource` and
  `ScriptNativeSetModeResource` keep the incoming argument pointer in `r1`,
  read it with `ldrsh [r1]`, and use `r2` for the two unrelated address
  offsets. Declaring the parameter as the generic `const s32 *` and casting a
  local alias to `const s16 *` makes agbcc move that alias to another register;
  pinning it back to `r1` only hides the wrong type. Declaring the actual
  `const s16 *` parameter and assigning the named numeric
  `GAME_STATE_ROOT_IWRAM_OFFSET` to the offset local produces the ROM
  naturally. Using `(u32)gMapGenerationRootOffset` instead gives agbcc a
  pointer-valued expression and changes register selection even though the
  linked number is identical. When the ROM reads a narrow argument directly
  from its incoming register, recover that parameter type before attempting
  declaration-order or arithmetic rewrites; use a linker symbol for an object
  address and a named integer constant for a layout displacement.
- **Separate repeated pointer jobs into their real lexical lifetimes.**
  `ScriptNativeSetFriendArms` computes the same friend-record slot twice: once
  to store the incoming ID and later to reload it for a definition lookup.
  Keeping one `slot` local alive across both jobs makes agbcc retain and
  coalesce it differently from the ROM. Two nested blocks, each with its own
  `u8 *slot`, express that neither pointer value survives into the other job;
  agbcc then uses r0 for both address calculations and reproduces the ROM
  without a register constraint. This is useful when the repeated values are
  semantically independent. Do not split one continuous pointer walk merely
  to influence allocation.
- **A callback assignment inside a call argument can expose its complete
  lifetime.** `CreateSoundFadeTask` both passes `SoundFadeTask` to
  `CreateTask` and invokes that callback immediately after initializing the
  task. Writing `callback = SoundFadeTask` as the callback argument records
  those two jobs in one expression. agbcc evaluates the manager first, loads
  the callback into r1, preserves it in sl while r1 stages the stack-passed
  payload size, and later calls it through `_call_via_sl`. This reproduces the
  ROM's 116-byte function without a register constraint. A separate callback
  assignment changes literal evaluation order; passing the function directly
  hides its second use. Use this form only when the callback is truly reused.
- **A switch table can make a local register mismatch global.** In
  `CreateSoundPlayerIdleWait`, the ROM keeps the player index in r6, the wait
  value and eventual task pointer in r4, the callback in r5, and the selected
  player's status in r0. Removing any one constraint changes allocation from
  the prologue through the jump table or task path even though the function
  stays 216 bytes. Reusing the callback after task creation now explains why
  a third saved register exists, but agbcc still swaps the callback and task
  registers relative to the ROM. Reusing the input parameters changes the
  prologue; moving callback initialization earlier moves its literal into the
  switch-table region. These results narrow the missing source shape, but none
  justifies fixed registers. Preserve the exact switch as symbolic assembly
  and keep the readable C candidate available for later whole-function
  recovery.
- **Use callers to reject a tempting signature swap.** The ROM's
  `CreateSaveWriteTask` wrapper preserves `save` in r5 and `size` in r4, while
  ordinary agbcc C uses r4 and r5 respectively. Swapping the C parameters can
  change that allocation, but both direct callers independently pass the save
  pointer in r0, size in r1, and completion pointer in r2. The signature is
  therefore evidence, not a tuning knob. Keep the verified prototype and move
  the exact wrapper to symbolic assembly when natural locals still disagree.
- **A same-size loop can still have an unresolved source shape.**
  `ScriptNativeCopyMapHalfwords` (0x08012D04) clears a record, clamps its input
  to 40 entries, reloads a mutable game-state root, and narrows each 32-bit VM
  argument into a halfword. A typed loop reproduces the 72-byte size, stack
  frame, literal pool, source cursor, branches, and stores with both available
  compiler snapshots. It still adds the record offset before shifting the
  index, while the ROM shifts first, and it uses the copied old index rather
  than the induction register as the left operand of the following addition.
  Explicit r2/r1 declarations hide those two unsolved choices; they do not
  explain them. Preserve the exact named assembly and the clean candidate in
  `src/nonmatching/` until a real type, lifetime, macro, or surrounding source
  relationship accounts for both differences.
- **Hardware-register semantics do not justify C register constraints.** The
  SRAM copy and verify entry points read and update `REG_WAITCNT`, then perform
  byte-wise cartridge transfers. Ordinary volatile C expresses that behavior,
  but both compiler snapshots place the WAITCNT value in r1 and the `0xFFFC`
  mask in r0; the ROM uses r0 and r1 respectively. A separate remaining-count
  local recovers the loop's r3 lifetime, and direct read-modify-write forms
  preserve the same unresolved swap. The address `0x04000204` is legitimate
  fixed GBA hardware, but `asm("r0")` and `asm("r2")` are still forbidden
  source claims. Keep these self-contained library routines in named assembly,
  expose the operation as clean C under `src/nonmatching/`, and use the
  platform `REG_WAITCNT` macro everywhere outside assembly.
- **Loop-invariant hoisting can change the saved-register frame.** In
  `SpriteAffineFind` (0x0807CC18), the ROM keeps the engine-root slot address in
  r8 and materializes `1 << slot` from a fresh r0 value on each pass. Clean
  agbcc hoists the invariant one into r8, moves the root address to r9, and
  grows the prologue and epilogue by six bytes. Direct constants, a named unit,
  plain `register`, global-pointer lifetime changes, and both frontends do not
  recover the ROM shape. Do not prevent legitimate invariant motion with an
  empty assembly barrier or force its temporaries into low registers. Keep the
  exact routine in assembly until a real source abstraction explains why the
  unit was rematerialized.
- **Use callers to distinguish scalar parameters from aggregate ABI guesses.**
  `SpriteAffineAllocate` has two adjacent signed-looking inputs that could be
  mistaken for one by-value coordinate record. Both real callers explicitly
  place separately sign-extended values in r1 and r2, and an aggregate probe
  makes agbcc narrow the low member through r0 instead of the ROM's r2. Keeping
  scalar inputs and introducing ordinary promoted `s32` locals recovers the
  ROM's r8 key lifetime and `ip` unit mask without register declarations. This
  does not finish the match: 5,040 dependency-valid setup orders still leave a
  final r3/r5 rotation and global-root handoff unresolved. Record partial
  allocator facts like these rather than preserving a superficially matching
  but unsupported ABI or compiler hint.
- **After adding a function, run the host tests, not just `make compare`.** The
  tests compile individual `.c` files on their own, so a new reference to a
  symbol the ROM link resolves -- `gSecondaryRuntime`, `gIwramBase`, anything
  `.set` in `asm/game_table_handlers.s` -- fails at link with "undefined
  reference" even though the ROM is byte-exact. Fix it by defining the symbol in
  that test's scaffold, never by changing the source back. This has now bitten
  five tests: test_item, test_map_field, test_map_native, test_script_native and
  test_input_random.
- **Preserve the old value of a strength-reduced loop counter explicitly.**
  `NcdReleaseSpriteArray` (0x08053FD4) uses a 16.16 induction value even
  though the counter only controls eight iterations. A normal local holding
  `previousIndex` before the increment makes agbcc emit the ROM's `mov`, add,
  arithmetic shift, and comparison sequence. Rewriting it as a conventional
  integer `for` loop changes both the counter representation and address
  calculation. This is a source-lifetime clue, not a register hint.
- **Describe payload fields relative to the task header.** In
  `CreateTask683C4` (0x080683C4), spelling both the allocation size and the
  owner-field address as raw `0x238` constants makes agbcc retain the size in
  a saved register and changes the prologue. Casting `task + 1` to the actual
  payload structure and assigning `state->owner` expresses the distinct
  source operations; agbcc then recomputes the address exactly as the ROM
  does. Recovering structure layout can therefore resolve an apparent
  register-allocation mismatch without pinning any register.
- **Model related IWRAM symbols as one partial aggregate when the code walks
  between them.** `CreateTask6EAFC` (0x0806EAFC) starts from
  `gMainTaskManager`, then adds the verified 0xD18 distance to reach the game
  state root slot at 0x03003FDC. A partial `TaskAdapterRuntime` with the task
  manager first, explicit unknown padding, and a `gameState` pointer expresses
  that relationship without embedding either RAM address in C. agbcc then
  retains the task-manager base across `CreateTask` and emits the ROM's second
  offset addition naturally. Treat this technique as a verified partial
  layout: keep unknown bytes named as padding and do not invent field meaning.
- **A field reload may express ownership better than parameter reuse.** In
  `CreateTask62304` (0x08062304), the constructor stores its owner in the task
  payload and immediately derives a resource pointer from that stored field.
  Reusing the `owner` parameter is logically equivalent, but agbcc retains it
  in a saved register and produces different instructions. Writing
  `state->resource = (u8 *)state->owner + ...` emits the ROM's reload from the
  payload and exact register lifetimes. This is meaningful C—the initialized
  task state becomes the source of the derived resource—not a dummy reload or
  register request.
- **Keep the callee prototype honest and narrow at the use site.**
  `TryPurchaseArmOrConsumable` (0x0805427C) sign-extends the result of
  `GameStateGetEntry2768Total` before comparing it with the copy limit. A
  locally narrowed return prototype emits the same instructions but conflicts
  with the function's real `s32` definition. Keeping the `s32` prototype and
  writing `(s16)GameStateGetEntry2768Total(...)` preserves both type
  consistency and the ROM's explicit `lsl`/`asr` pair. A matching instruction
  sequence is not sufficient if it relies on incompatible declarations across
  translation units.
### Cast unsigned layout dimensions at the comparison site

`GeneratedMapChooseAttributeIndex` multiplies the unsigned KMP width and
height fields, but the ROM compares both the initial and advancing flat index
with signed branches.  Keeping the shared header fields unsigned and casting
each operand to `s32` at this use site preserves both facts.  A cast applied
only after the multiplication changes agbcc's multiplication destination; a
signed temporary changes it in the opposite direction.  Casting the operands
in the repeated expression produces the ROM's `muls r0, r1` and signed
`bge`/`blt` sequence naturally.

The function's success path precedes its `-1` failure block in the ROM.  An
explicit result local with `no_match` and `done` labels retains that layout;
early-return forms cause agbcc to invert the condition and move the success
block.  The labels represent the observed source control flow and do not add
dead code or compiler-only behavior.

### Load a global pointer slot before scaling an in-place index

The actor byte accessors at 0x0800943C..0x080094B4 load the address of
`gSecondaryRuntime` before multiplying the actor index by the 1672-byte record
stride. Writing `actor += (u32)gSecondaryRuntime` directly lets agbcc defer the
global load until after the multiplication and changes the instruction order.
Initializing a real pointer-to-pointer local first, then scaling `actor`, then
dereferencing that slot reproduces the ROM naturally.

Keeping the running address in the `actor` parameter is also significant for
signed-byte getters. It makes the load destination and base both r0, so agbcc
uses `ldrb` followed by explicit sign-extension shifts. A separate base local
usually keeps the address live in another register and permits `ldrsb` instead.
Both sequences implement the same C type; the difference comes from register
lifetime, not from a different compiler or a required register constraint.

### Keep branch results distinct until their shared narrowing

`EncodeHexDigitFromS16` loads its digit into a signed 32-bit local, copies that
local to a separate result in each branch, applies the branch-specific ASCII
offset, and narrows the shared result to `s8` at return. Collapsing the result
into the input lets agbcc merge the branches into `+ '0'` followed by a
conditional `+ 7`. The explicit result expresses the observed two-result
source flow and reproduces the ROM without dead code or compiler hints.


### Preserve a stored halfword as a distinct value before a signed comparison

`GameStateRecordSetField2` and `GameStateRecordAddField2` write a value through
a `u16` field and then compare that stored-width value with a signed `s16`
limit. Keeping a separate `u16 storedValue` makes the truncation part of the C
model. agbcc consequently emits the ROM's explicit zero-extension followed by
sign-extension and retains the record pointer in r1 and the unsigned limit in
r2. Reusing only the `s32` arithmetic value removes those conversions and, in
the add routine, swaps the record and limit registers.

This is useful beyond this record family: when the ROM stores a narrow value
and immediately compares it at that width, model the stored representation as
a separate exact-width local. Do not reproduce the register choice with a
forced-register declaration.

### Split assembly sections after removing an interior range

Replacing 08055EC8..08055F4C with C initially moved the following assembly
resolver from 08055F4C down to 08055EC8. The local function bytes were exact,
but every relocated caller changed because the surrounding assembly was still
one continuous section. The correct fix is a new `.section .rom.00055F4C`
boundary before the surviving resolver. Whenever C replaces bytes from the
middle of an assembly section, anchor the first surviving byte in its own
addressed section before trusting a function-level object comparison.

### Reject pointer-to-integer steering for a register-only match

`CountConsumableInventoryCopies` at 0x08057078 scans 256 signed-halfword
inventory slots. The ROM loads the game-state pointer, adds `0x31D0`, and then
advances the resulting pointer by two bytes per iteration. This is ordinary
pointer arithmetic. The natural C candidate in
`src/nonmatching/consumable_inventory.c` expresses exactly that operation,
but agbcc assigns the loaded base and offset to different low registers.

A pointer/address union was found that produced identical bytes by retaining
the pointer temporarily as a `u32`. That representation does not explain an
operation performed by the ROM; it only changes register allocation. It was
therefore rejected as compiler steering and the exact function was restored
to assembly. This is the boundary to apply elsewhere: integer arithmetic is
faithful when the generated instructions operate on values as integers, but
an integer spelling used only to exchange registers is a documented
nonmatching hypothesis, not a completed decompilation.

The two independent fixed-point counters are also significant. One advances
through all 256 slots; the other advances only on a match and therefore
becomes the copy count. Replacing either with a conventional integer loop is
behaviorally correct but does not reproduce this compiler's instruction
sequence.

### Keep the global slot, then write both indexed operations directly

`ScriptResourceSet` at 0x0807E9F4 retains the address of
`gScriptBytecodeRoot` across allocation, copy, and string calls. Expressing
that lifetime with `struct ScriptBytecodeRoot **root =
&gScriptBytecodeRoot` produces the ROM's r9 value without a register hint.
The context layout also reveals separate general and resource-node heaps at
offsets 0 and 4, followed by the resource-bucket pointer at offset 8; naming
those fields removes the previous raw byte offsets.

The final hash insertion is sensitive to expression shape. Computing a
temporary typed `head = &buckets[bucket]` makes agbcc load the bucket base into
r0 and scale the index into r1. The ROM uses the opposite allocation. Writing
the two natural operations directly,
`node->next = context->resourceBuckets[bucket]` followed by
`context->resourceBuckets[bucket] = node`, makes agbcc keep the base in r1 and
scale the index in r0, matching all 152 bytes. A formerly matching candidate
cast the bucket pointer through `u32` solely to obtain that allocation; the
direct typed form proves the cast was unnecessary compiler steering.

The adjacent generic resource-table family at 0x0807EB18..0x0807EC58 confirms
the abstraction. Passing the heap and `struct ScriptResourceNode **` bucket
array explicitly lets the same typed lookup, insertion, and removal bodies
compile to all 320 original bytes without special source shaping. In
particular, direct `buckets[bucket]` expressions reproduce the ROM's scaled
index operations in all three routines. When a global wrapper resists a clean
match, decode its explicit-context sibling before changing pointer
representation; the sibling can reveal both the intended types and the
natural expression form.

### A shared word type can recover a real alias relationship

`GameStateAddResourceCounter` stores a u32 counter through a runtime address,
then reloads that address from its IWRAM root slot before clamping the value.
A typed `GameStateResourceCounter **` lets agbcc prove the counter store cannot
modify the pointer slot, so it forwards the first address and emits a shorter
routine. A pointer/integer union forced the reload but did not model an
operation and was rejected.

The engine also uses this root as shared 32-bit storage. Expressing the slot as
`u32 *`, then converting its loaded address to the decoded structure at the
field access, places both the root and counter in the u32 alias class. The
counter store may therefore overlap the root word, so agbcc emits the ROM's
second `ldr`, address add, and exact r2/r3/r4 allocation without a barrier or
machine-register request. This is a legitimate raw-word representation only
because the ROM visibly loads the root as a word, adds the field offset as
integer arithmetic, and reloads after the store; the nearby
`PRET_PTR_INT_OK` note records that evidence.

### Do not use an uninitialized register variable to create an allocation cycle

The former `SpriteInterpolationInit` reconstruction initialized a variable
pinned to r3 from a pointer pinned to r6 before the r6 value itself had been
assigned. That source happened to compile to the desired allocation, but it
read an indeterminate automatic value and therefore did not model a valid game
operation. An empty assembly memory barrier then preserved three more chosen
lifetimes. Neither construct is acceptable recovered C.

Without those hints, agbcc emits the same 94-byte body and the same control
flow, but rotates storage, count, and the Y output among r7, r3, and r6. A
state-field reload recovers the Y output in r3 but leaves storage and count
swapped. Exhaustive testing of all 120 declaration orders for the five
relevant locals found no candidate with the ROM's first five instructions;
assignment ordering, direct and incremental layout expressions, and both
compiler frontends also failed. When an exact match depends on reading an
uninitialized value, preserve the routine in named assembly and keep the
well-defined typed C as a nonmatching reference.

### A matching size does not make a forced saved-register cycle natural

Removing the sole r4 constraint from `SpriteProjectPoint` leaves its size at
104 bytes and retains every arithmetic and memory operation, yet agbcc rotates
six long-lived values among r4-r9. The direct typed expression is shorter at 96
bytes, so it does not explain the ROM either. Exhaustively permuting the six
declarations while preserving assignment order tested all 720 orders without
recovering the ROM prologue.

This is a useful stopping condition for a local declaration search: exact size
and semantics show that the candidate is close, while failure across the full
declaration-order space shows that another source-shape fact is missing. Do
not encode the observed r4 choice as C. Keep the exact symbolic assembly and a
typed nonmatching reference until callers or neighboring state layout reveal
that missing fact.

### A dead fourth argument does not reserve its ABI register

The three sprite vector rotations formerly pinned a repeatedly loaded sine or
cosine value to r3. Because r3 is the fourth argument register, a plausible
prototype-recovery hypothesis was that the routines had an unknown fourth
parameter which was reused as scratch. agbcc disproves that shape: when the
incoming value is overwritten before use, it treats the parameter as dead and
allocates the later table value exactly like an ordinary local. It does not
reserve r3 merely because the source prototype names a fourth argument.

Routing the first input load through that local also coalesces away, and 2,000
declaration orders all generate the same shorter allocation. A register choice
cannot be justified by adding an unused ABI parameter; caller evidence and an
observable use are required. These routines therefore use the normal PRET
fallback until a different source-level lifetime is discovered.

### Compiler selection cannot explain the affine-transform hints

Removing all eleven register constraints and both empty barriers from the two
affine-transform helpers produces different results with the project's two
compiler snapshots. New agbcc emits 140/116 bytes for position packing and
matrix construction; old agbcc emits 144/120 bytes; the ROM uses 152/124
bytes. The one-at-a-time hint tool also reports every remaining hint as
load-bearing for the old reconstruction.

These results establish only that the current source shape is incomplete.
They do not justify the constraints or prove that either compiler is wrong.
When both plausible compiler revisions produce smaller ordinary C, retain the
typed algorithm as a nonmatching reference and keep the exact symbolic routine
in assembly until a caller, type, alias, or lifetime supplies new evidence.

### Exact size is insufficient when saved-register allocation differs

The three affine OAM writers at 0x0807CE50..0x0807D01C use four signed matrix
coefficients stored in the fourth halfword of four consecutive eight-byte OAM
entries. Natural typed C compiled by both available agbcc snapshots produces
148/152/148-byte routines; the ROM uses 152/156/152 bytes. Reusing the angle
local for the X-scale reciprocal recovers those three section sizes, but it
rotates the long-lived angle, scales, destination, sine, and cosine through
different saved registers. Matching section length therefore does not make a
candidate an exact or authentic recovery.

The former source forced twelve register allocations in each routine and used
uninitialized `tableHold` and `valueHold` locals as operands to empty inline
assembly. Those reads are invalid C and cannot represent source-level game
operations. Typed access, signed-halfword locals, volatile table access,
parameter reuse, both compiler revisions, and direct versus staged expressions
did not recover the ROM allocation. The exact routines remain named assembly;
`src/nonmatching/sprite_affine_matrix.c` preserves the clean algorithm and the
four-coefficient OAM layout for further source-shape work.

### Calls can require reloading a mutable global root

`ScriptExecutionStateInitialize` at 0x0807EEC4 initializes a 0x234-byte
execution-state object reached through `gScriptBytecodeRoot->context`. A local
copy of the context pointer looks simpler, but agbcc then retains it across
calls and emits a 172-byte routine. The ROM is 204 bytes and reloads the global
root after calls that could change or alias it.

Writing each access through the typed global-root expression reproduces those
reloads without `volatile`, pointer-to-integer casts, barriers, or requested
registers. This is source-level alias behavior: an external call can modify a
global pointer, while it cannot modify an automatic copy of that pointer.
Prefer the direct global expression when the ROM visibly reloads a mutable
root after calls; cache it only when the generated code and ownership model
show that the pointee remains stable.

### Let the function literal pool supply trailing alignment

`ScriptResetExecutionState` at 0x0807F0EC ends with a two-byte alignment gap
before its compiler-generated `gScriptContext` literal. That gap belongs to
the function section and appears naturally when agbcc and the assembler emit
the literal pool. Adding a separate two-byte tail object after the C function
incorrectly grows the section to 116 bytes; the unadorned function produces
the ROM's exact 112 bytes.

### Adjacent constants can reproduce a subtraction chain naturally

`InitializeDialogueRuntime` assigns the constants 0x1F43, 0x1E42, 0x1D49,
and 0x1C4C to four consecutive halfwords. agbcc loads the first two constants,
then derives the latter pair from 0x1E42 with `subs #249` and `subs #253`.
Writing the four independently named constants in ordinary assignments emits
that exact ROM sequence; an artificial temporary or explicit subtraction is
unnecessary. Check the generated object before rewriting related constants as
source-level arithmetic, because agbcc may already perform the sharing visible
in the ROM.

### A reused callback can explain a saved register and call veneer

At 0x0801097C, the ROM loads a task callback into `r7`, passes it to
`CreateTask`, and later invokes it through the original `bx r7` veneer. A
candidate that called the veneer as a separate named function left the
callback dead after `CreateTask`, so agbcc could use `r1` alone and missed the
ROM's saved-register layout. Keeping the callback as a typed local and calling
that same local after task creation gives agbcc the complete original lifetime
and emits `_call_via_r7`. The linker name is aliased to the existing veneer
at 0x08080BDC; no compiler option or synthetic C dependency is involved.

The same source pattern recovers `CreateSoundFadeTask` at 0x080056AC. Its
callback assignment occurs as `CreateTask`'s second argument because the ROM
loads the manager into r0 before loading the callback into r1. The later typed
callback call keeps that value live in sl, and agbcc emits `_call_via_sl` at
the existing `bx r10` veneer at 0x08080BE8. This evidence supersedes the
earlier hypothesis that the high-register lifetime could not be expressed in
natural C.

### Library division calls do not force a field reload

`GeneratedMapCanCarveTwoCellStep` (0x080718A0) divides by the map width in
each switch case. Caching `width = map->width` in one function-wide local
makes it a single pseudo that conflicts with the map pointer in the south
case (which still needs `map->height`), so agbcc moves the map pointer to r6
in every case. The ROM instead overwrites the map pointer with the width in
the east, west, and north cases. Reading `map->width` directly at each use
reproduces this: `__umodsi3` and `__udivsi3` are libcalls that agbcc knows
cannot modify memory, so CSE reuses one load per case and gives each case its
own short-lived width value. A cached local is not always the "simpler"
source; when the ROM reuses the pointer register, try the direct field
expression first.

The same routine's shared `cmp r0, #0; bne false; movs r0, #1` tail comes
from assigning the probed cell in each case and testing it once after the
switch (`if (cell != 0) return FALSE; return TRUE;`). Returning the
comparison inside each case, or writing `return cell == 0`, changes the
block order.

### A loop turns `field = -1` into a read-modify-write

Outside a loop, `room->roomIndex = -1` on an `s16` compiles to one `strh`.
Inside a loop, agbcc hoists the `0xFFFF` constant into a register first, and
the store becomes `ldrh`, `orr` with that register, `strh`, which looks like
`|= 0xFFFF` or a bitfield update. The maze generator at 0x08070238 clears 64
runtime rooms this way. Before inventing a bitfield or a volatile field to
explain an `ldrh`/`orr`/`strh` of all-ones, check whether the store is in a
loop and try the plain assignment.

### A missing record type can be the whole register-allocation problem

`LinkBuildSendPacket` (0x080049F4) was deferred because every `u16 *`
spelling swapped its root and checksum registers. It is the SDK's
`MultiSioSendDataSet`, and its buffers are `struct MultiSioPacket *` with a
four-byte header before the data. Writing `packet->data` instead of
`packet + 2` matched it and its receive-side sibling without other changes.
When a pointer is consistently advanced by a fixed header size, try the
record type before reordering statements.

### A volatile record view adds a read before a member store

agbcc emits an `ldrh` of the member before storing to a plain `u16` member
of a `volatile struct` whose other members are bitfields. The MultiSio
routines store SIOMLT_SEND through SIOCNT+2 with no such read, and clear the
SIOCNT IRQ bit with a byte read-modify-write of SIOCNT+1, the bitfield store
`ifEnable = 0`. Both match through the SDK's ordinary (non-volatile)
`SioMultiCnt` pointer view. A separate halfword register macro for SIOMLT_SEND
instead loads a second literal. Use the ROM's access pattern to decide whether
the original reached a register through a volatile scalar or a record view.

### `x | (c ? K : 0)` is distributed by fold, so OR-chain order matters

For `a | (c ? K : 0)` agbcc's `fold` rewrites the conditional into
`c ? a | K : a`. Where the result feeds further ORs, the arms are expanded
separately (`MultiSioMain`, 0x080048C0, recomputes `recv | conn << 8` in both
arms); later conditionals become a copy plus a conditional `orr`. The
term *order* of a flat left-associative chain therefore decides which terms
are duplicated, and parenthesized regroupings of the same order do not help.
When an OR of flags has duplicated arms in the ROM, enumerate the term orders
of a plain chain first; a 42-shape tree search over two fixed orders missed
the match that a three-term permutation found.

### Copy a register block the way the ROM loads it

`MultiSioIntr` reads SIOMULTI0..3 with two word loads and two word stores to
the stack, which is `*(u64 *)buffer = *(u64 *)REG_ADDR_SIOMULTI0`. An
eight-byte structure assignment emits `ldmia`/`stmia` instead.

### Check libgcc before decompiling an unnamed callee

A `bl` to an unnamed routine taking two words may be a compiler support call.
`ValidateSaveBlock` called 0x080815C0 with the save format and `0x3F828F5C`;
that routine is libgcc's `__nesf2`, and the constant is `1.02f`. Writing the
field as `f32` and comparing with `!=` reproduces the call. Before treating a
math-looking routine as game code, link the members of
`tools/agbcc/lib/libgcc.a` at the candidate address and compare (see
`src/libgcc/README.md`): the soft-float and 64-bit helpers are C compiled by
`old_agbcc`, and only the `lib1thumb.asm` division helpers are hand-written.

### A store through a union member can explain a pointer reload

agbcc keeps a pointer loaded from memory in a register across stores whose
type cannot alias it. When the ROM reloads such a pointer right after a
halfword store, test whether the stored field is a union member: a union
access gets an alias set that conflicts with the pointer load, so agbcc
reloads it. `ObjectPathTaskA` (0x0801B6AC) reloads `state->object` after
writing the object's +0x1D4 x and y; modeling that pair as
`union { struct { s16 x, y; } axes; u32 packed; }` matched all four
callbacks and both constructors of the family, while plain `s16` stores
kept the pointer live. Compiling with `-fno-strict-aliasing` produced
similar reloads, which is a useful diagnostic that some alias is missing
from the source, but never a fix: find the type that expresses it.
Remember that agbcc aligns every struct and union to four bytes: a union
for a pair at a halfword-aligned offset such as +0x312 must start at the
preceding word (+0x310), or the fields shift by two bytes.

### A literal offset and an offset symbol allocate differently

agbcc treats `gIwramBase + 0x3FD6` and `gIwramBase + (u32)gSoundIrqModeOffset`
differently even though both load the offset from the literal pool. The
symbol form gets its own pseudo register, which local allocation ties to the
sum because it dies there (`ldr r1, =off; adds r1, r2, r1`). A `const_int`
too large for an add immediate is left to reload. Reload loads it into a
spill register chosen by rotation, so it lands apart from the sum
(`ldr r3, =off; adds r1, r2, r3`) and can change from one use to the next.
`SoundSetIrqMode` (0x08001A60) matched only with literal offsets for both
the mode byte and the interrupt table pointer at +0x808; every variant using
the existing `gSoundIrqModeOffset` symbol was off by these two loads. Its
reader, `SoundGetIrqMode`, matches with the symbol. So when an
`ldr rX, =offset; adds` pair uses a different register from its neighbours,
try the plain constant before reshaping the expression.

### A guarded do-while keeps a field load that a `for` loop shares

For `for (i = 0; i < p->count; ...)`, agbcc's first jump pass copies the
exit test in front of the loop before CSE runs. If the code just before
the loop already loaded `p->count` (for example to locate an array that
follows it), CSE reuses that load for the copied test. When the ROM loads
the same field again right before the loop's `count <= 0` branch, write
the guard and the loop yourself:

```c
values = &state->steps[state->count];
if (state->count > 0)
{
    i = 0;
    do
    {
        ...
        i = (s16)(i + 1);
    } while (i < state->count);
}
```

`LinearInterpolationTask` (0x0800363C) matched this way. The `for`,
`while`, reversed-comparison, and reordered-pointer versions all shared the
load and were 131+ bytes off, mostly because of the shift.

### A sign-extended parameter copied out of r0 is still unexplained

agbcc promotes every `s16`/`u16` variable as unsigned. An `s16` parameter
used more than once is zero-extended on entry (`lsls; lsrs rT; mov rV, rT`)
and sign-extended again at each signed use. Prototyped, K&R, and
prototype-plus-K&R definitions all do this. `s32` locals initialized from
`s16` parameters (the `CreateFieldEventTask` form) sign-extend once, but
straight into the saved register (`lsls; asrs rV`). The interpolation
constructors at 0x08003438 and 0x08003548 do neither: they sign-extend into
r0 and then copy (`lsls r0, r0, #16; asrs r0, r0, #16; adds r7, r0, #0`).
For frames, r0 is then reused unchanged as the direct call's first
argument. No source form tried so far reproduces this; see the
decompilation notes for the variants.

### A backward `goto` is not a loop to agbcc's optimizer

`ColorCycleTask` (0x080039E0) ends one stage by resetting `task->stage` and
branching back to its `switch`. Written as `for (;;) { switch ... }`, the
loop optimizer hoists the IWRAM and context-offset literals out of the
"loop" and needs two more saved registers (r9, r10). agbcc only optimizes
loops marked by `for`/`while`/`do`, so a `restart:` label with
`goto restart;` keeps both literal loads inside the stage, as in the ROM.
The function then matched once the rotation loop was right.

### Load a loop bound into a local when the body stores through `u16 *`

Stores through `u16 *` may alias an `s16` struct field, so
`for (i = 0; i < state->count - 1; i++)` reloads `state->count` on every
iteration. When the ROM loads the bound once and counts down (`subs r3, #1;
bne`), copy it first: `count = state->count; for (i = 0; i < count - 1;
i++)`. A down-counting source loop (`i = count - 1; i > 0; i--`) gives
`bgt` instead of the reversed loop's `bne`.

### `lsls r0, #16; cmp r0, =0xFFFF0000` is a halfword test of an `s32` result

`BattlePartyFindDefaultIndex` returns `s32` (declaring it `s16` adds a
sign extension to the callee). Callers that only test it against "not
found", such as `PartyMemberLoadDefinition` (0x08008740) and
`RuntimeActorLoadPartyMember` (0x080087EC), shift it left and compare
with 0xFFFF0000. That is the code for
`(u16)BattlePartyFindDefaultIndex(id) == 0xFFFF`
(`BATTLE_PARTY_NONE`). The signed `(s16)... == -1` form emits
`asrs; movs #1; negs; cmp`. That form is still right for callers that go
on to use the index, such as `GameStateFindRecord35E0`.

### Struct members, not byte offsets, for stores beyond the immediate range

A run of halfword stores at +0x4A, +0x4C, ... through `*(s16 *)(p + 0x4A)`
casts makes agbcc chain the addresses (`adds r1, #2`). Typed members
(`record->value4A`) give the ROM's fresh `adds rX, rBase, #imm` per store,
with the value loaded first. `RuntimeActorLoadPartRecord` (0x080085E8)
went from 81 bytes off to an exact match just by introducing
`struct ActorRecord`/`struct ActorPartRecord`. With the table in a local
(`table = gBattleCharacterDefinitions; definition = &table[index];`), its
literal is loaded before the multiply, as the ROM does. `&gBattle...[i]`
puts it after.

### A known-zero test value can replace a later `= 0` store

agbcc's CSE records that a register is 0 after a `beq` on it, and on Thumb
it prefers that register to a fresh `movs rX, #0` when storing a zero.
`ActorFlagWaitTask` (0x0800F040) computes `value` as either a field or the
field ANDed with a mask, tests it, and later stores 0 to `*busy`. With a
named `value`, that store became `str r4` and pulled `value` into a saved
register across the intervening call. The ROM stores a fresh 0 and needs
only two saved registers. Testing each case separately and jumping to a
shared `done:` label leaves no single known-zero register. Cross-jumping
still merges the two tests into the ROM's single `cmp r0, #0` at the join.

### `ldrsh [p, #off + 2]` is the integer half of a 16.16 field

A signed halfword load from two bytes past a word field is how agbcc
compiles `fixed >> 16` for a 16.16 fixed-point word in memory.
`RuntimePublishLocalActorRecord` (0x0800D130) reads +0x1A and +0x1E: the
high halves of the actor's coordinates at +0x18 and +0x1C (see
`RuntimeActorPartSetFixed18And1C`). Typing those as `s16` fields at +0x1A
gives `ldrh`, not `ldrsh`.

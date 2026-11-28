Imported from the libgcc sources in pret/agbcc (`libgcc/fp-bit-base.c`,
`libgcc/libgcc2.c`, `libgcc/longlong.h`), unmodified. They are compiled the way
agbcc's own `libgcc/Makefile` builds `libgcc.a`: preprocessed with `-undef
-nostdinc`, compiled by `old_agbcc -O2`, and padded with `.align 2, 0`.

The cartridge links five of those objects. Each wrapper here reproduces one
object's recipe:

| Wrapper | agbcc object | ROM |
|---|---|---|
| `muldi3.c` | `_muldi3.o` | `08080D64` |
| `fp-bit.c` | `fp-bit.o` (single precision) | `08080F0C` |
| `dp-bit.c` | `dp-bit.o` (double precision) | `08081858` |
| `lshrdi3.c` | `_lshrdi3.o` | `080825F4` |
| `negdi2.c` | `_negdi2.o` | `08082628` |

`fp-bit-base.c` and `libgcc2.c` are only included by the wrappers and are not
compiled on their own. The integer division helpers between these objects
(`__divsi3`, `__udivsi3`, `__modsi3`, `__umodsi3`, `_call_via_rX`) come from
agbcc's hand-written `lib1thumb.asm` and stay in assembly.

The license terms are in each file's header: GPL version 2 or later, with the
libgcc exception that permits linking the compiled code into other programs.

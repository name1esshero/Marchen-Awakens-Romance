/* Single-precision soft float: agbcc's libgcc/Makefile builds fp-bit.c by
 * prefixing fp-bit-base.c with these two definitions. */
#define FLOAT
#define FLOAT_BIT_ORDER_MISMATCH
#include "fp-bit-base.c"

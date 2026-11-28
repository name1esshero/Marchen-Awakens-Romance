/* Double-precision soft float: agbcc's libgcc/Makefile builds dp-bit.c by
 * prefixing fp-bit-base.c with these two definitions. */
#define FLOAT_BIT_ORDER_MISMATCH
#define FLOAT_WORD_ORDER_MISMATCH
#include "fp-bit-base.c"

"""Check the vendored libgcc soft-float and 64-bit helpers on the host.

The ROM links these objects from src/libgcc/. This compiles the same wrappers
with the host compiler and compares the results with the host's IEEE
arithmetic. Doubles use the old ARM FPA layout (most-significant word first),
which dp-bit.c selects with FLOAT_WORD_ORDER_MISMATCH.
"""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

HARNESS = r'''
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef union { float f; uint32_t u; } Single;
typedef union { double d; uint64_t u; } Double;

float __addsf3(float, float);
float __subsf3(float, float);
float __mulsf3(float, float);
float __divsf3(float, float);
int __nesf2(float, float);
int __eqsf2(float, float);
int __ltsf2(float, float);
int __gtsf2(float, float);
float __floatsisf(int);
int __fixsfsi(float);
float __negsf2(float);
double __extendsfdf2(float);
double __adddf3(double, double);
double __subdf3(double, double);
double __muldf3(double, double);
double __divdf3(double, double);
int __nedf2(double, double);
int __ltdf2(double, double);
double __floatsidf(int);
int __fixdfsi(double);
float __truncdfsf2(double);
long long __muldi3(long long, long long);
long long __lshrdi3(long long, int);
long long __negdi2(long long);

static int failures;
#define CHECK(cond, ...) do { if (!(cond)) { failures++; if (failures < 20) printf(__VA_ARGS__); } } while (0)

/* The FPA keeps the high word of a double first; the host keeps it last. */
static double ToFpa(double value)
{
    Double in = {value}, out;
    out.u = (in.u << 32) | (in.u >> 32);
    return out.d;
}
#define FromFpa ToFpa

static uint32_t state = 12345;
static uint32_t Next(void)
{
    state = state * 1103515245u + 12345u;
    return state;
}

static float RandomFloat(void)
{
    Single value;
    do
        value.u = (Next() & 0x807FFFFFu) | ((0x60u + (Next() % 0x40u)) << 23);
    while (!isnormal(value.f));
    return value.f;
}

static double RandomDouble(void)
{
    Double value;
    value.u = ((uint64_t)Next() << 32) | Next();
    value.u = (value.u & 0x800FFFFFFFFFFFFFull) | ((uint64_t)(0x3C0 + Next() % 0x80) << 52);
    return value.d;
}

static int SameFloat(float a, float b)
{
    Single x = {a}, y = {b};
    return x.u == y.u;
}

static int SameDouble(double a, double b)
{
    Double x = {a}, y = {b};
    return x.u == y.u;
}

int main(void)
{
    int i;
    Single version;

    /* The save header's format version is the single 1.02. */
    version.f = 1.02f;
    CHECK(version.u == 0x3F828F5Cu, "1.02f bits %08x\n", version.u);
    CHECK(__nesf2(version.f, 1.02f) == 0 && __nesf2(version.f, 1.0f) != 0, "nesf2\n");
    CHECK(__eqsf2(0.0f, -0.0f) == 0, "signed zeros compare equal\n");

    for (i = 0; i < 20000; i++)
    {
        float a = RandomFloat(), b = RandomFloat();
        double c = RandomDouble(), d = RandomDouble();
        int n = (int)Next();
        long long x = ((long long)Next() << 32) | Next();
        long long y = ((long long)Next() << 32) | Next();

        CHECK(SameFloat(__addsf3(a, b), a + b), "add %a %a\n", a, b);
        CHECK(SameFloat(__subsf3(a, b), a - b), "sub %a %a\n", a, b);
        CHECK(SameFloat(__mulsf3(a, b), a * b), "mul %a %a\n", a, b);
        CHECK(SameFloat(__divsf3(a, b), a / b), "div %a %a\n", a, b);
        CHECK((__ltsf2(a, b) < 0) == (a < b), "lt %a %a\n", a, b);
        CHECK((__gtsf2(a, b) > 0) == (a > b), "gt %a %a\n", a, b);
        CHECK(SameFloat(__negsf2(a), -a), "neg %a\n", a);
        CHECK(SameFloat(__floatsisf(n), (float)n), "floatsisf %d\n", n);
        if (fabsf(a) < 2147483520.0f)
            CHECK(__fixsfsi(a) == (int)a, "fixsfsi %a\n", a);
        CHECK(SameDouble(FromFpa(__extendsfdf2(a)), (double)a), "extend %a\n", a);

        CHECK(SameDouble(FromFpa(__adddf3(ToFpa(c), ToFpa(d))), c + d), "dadd %a %a\n", c, d);
        CHECK(SameDouble(FromFpa(__subdf3(ToFpa(c), ToFpa(d))), c - d), "dsub %a %a\n", c, d);
        CHECK(SameDouble(FromFpa(__muldf3(ToFpa(c), ToFpa(d))), c * d), "dmul %a %a\n", c, d);
        CHECK(SameDouble(FromFpa(__divdf3(ToFpa(c), ToFpa(d))), c / d), "ddiv %a %a\n", c, d);
        CHECK((__ltdf2(ToFpa(c), ToFpa(d)) < 0) == (c < d), "dlt %a %a\n", c, d);
        CHECK((__nedf2(ToFpa(c), ToFpa(c)) == 0), "dne %a\n", c);
        CHECK(SameDouble(FromFpa(__floatsidf(n)), (double)n), "floatsidf %d\n", n);
        CHECK(__fixdfsi(ToFpa((double)n + 0.25)) == (int)((double)n + 0.25), "fixdfsi %d\n", n);
        CHECK(SameFloat(__truncdfsf2(ToFpa((double)a)), a), "trunc %a\n", a);

        CHECK(__muldi3(x, y) == (long long)((unsigned long long)x * (unsigned long long)y),
              "muldi3\n");
        CHECK(__lshrdi3(x, i % 64) == (long long)((unsigned long long)x >> (i % 64)),
              "lshrdi3 %d\n", i % 64);
        CHECK(__negdi2(x) == (long long)(0 - (unsigned long long)x), "negdi2\n");
    }
    printf("%d failures\n", failures);
    return failures != 0;
}
'''


class LibgccTests(unittest.TestCase):
    def test_soft_float_and_long_long_helpers_match_host_ieee(self):
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            (folder / 'test.c').write_text(HARNESS)
            exe = folder / 'test'
            sources = [str(ROOT / 'src/libgcc' / name) for name in
                       ('fp-bit.c', 'dp-bit.c', 'muldi3.c', 'lshrdi3.c', 'negdi2.c')]
            subprocess.run(['gcc', '-O1', '-fno-builtin', '-ffp-contract=off', '-w',
                            str(folder / 'test.c'), *sources, '-lm', '-o', str(exe)],
                           check=True)
            result = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)


if __name__ == '__main__':
    unittest.main()

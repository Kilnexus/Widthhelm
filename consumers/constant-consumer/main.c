#include <integer-representation/representation.h>

#include <limits.h>
#include <stdio.h>

static int checks = 0;
static int failures = 0;

#define CHECK(test) do {                                                       \
    ++checks;                                                                  \
    if (!(test)) {                                                             \
        ++failures;                                                            \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #test);       \
    }                                                                          \
} while (0)

#define SENTINEL 0x13579BDF2468ACE0LL

int main(void)
{
    long long lo = SENTINEL, hi = SENTINEL, out = SENTINEL;

    /* Closed representable ranges for common C integer types. */
    CHECK(irep_range(8, 0, &lo, &hi) && lo == -128 && hi == 127);
    CHECK(irep_range(32, 1, &lo, &hi) && lo == 0 && hi == 4294967295LL);
    CHECK(irep_range(64, 0, &lo, &hi) && lo == LLONG_MIN && hi == LLONG_MAX);
    CHECK(irep_range(1, 0, &lo, &hi) && lo == -1 && hi == 0);
    CHECK(irep_range(1, 1, &lo, &hi) && lo == 0 && hi == 1);
    CHECK(irep_range(8, 2, &lo, &hi) && lo == 0 && hi == 255);
    CHECK(irep_range(8, -1, &lo, &hi) && lo == 0 && hi == 255);

    /* Unsigned 64-bit cannot form a closed interval in long long. Failure
       must leave both outputs at the sentinel value. */
    lo = SENTINEL;
    hi = SENTINEL;
    CHECK(!irep_range(64, 1, &lo, &hi));
    CHECK(lo == SENTINEL && hi == SENTINEL);

    const int bad_widths[] = {-1, 0, 65, 66, INT_MIN, INT_MAX};
    for (size_t i = 0; i < sizeof bad_widths / sizeof bad_widths[0]; ++i) {
        lo = SENTINEL;
        hi = SENTINEL;
        CHECK(!irep_range(bad_widths[i], 0, &lo, &hi));
        CHECK(lo == SENTINEL && hi == SENTINEL);
    }
    CHECK(!irep_range(8, 0, NULL, &hi));
    CHECK(hi == SENTINEL);
    CHECK(!irep_range(8, 0, &lo, NULL));
    CHECK(lo == SENTINEL);

    /* An enum constant such as CF_STATUS_OK == 0 carried as signed 32-bit
       narrows exactly to signed 8-bit. */
    CHECK(irep_exact_convert(0, 32, 0, 8, 0, &out) && out == 0);

    out = SENTINEL;
    CHECK(irep_exact_convert(-128, 16, 0, 8, 0, &out) && out == -128);
    out = SENTINEL;
    CHECK(irep_exact_convert(127, 16, 0, 8, 0, &out) && out == 127);
    out = SENTINEL;
    CHECK(!irep_exact_convert(128, 16, 0, 8, 0, &out));
    CHECK(out == SENTINEL);
    out = SENTINEL;
    CHECK(!irep_exact_convert(-129, 16, 0, 8, 0, &out));
    CHECK(out == SENTINEL);

    /* Unsigned narrow targets wrap modulo 2^width. */
    out = SENTINEL;
    CHECK(irep_exact_convert(255, 32, 0, 8, 1, &out) && out == 255);
    out = SENTINEL;
    CHECK(irep_exact_convert(256, 32, 0, 8, 1, &out) && out == 0);
    out = SENTINEL;
    CHECK(irep_exact_convert(-1, 32, 0, 8, 1, &out) && out == 255);
    out = SENTINEL;
    CHECK(irep_exact_convert(-257, 32, 0, 8, 1, &out) && out == 255);

    /* Unsigned 64-bit target only accepts values in 0..LLONG_MAX. */
    out = SENTINEL;
    CHECK(irep_exact_convert(LLONG_MAX, 64, 0, 64, 1, &out) && out == LLONG_MAX);
    out = SENTINEL;
    CHECK(!irep_exact_convert(-1, 64, 0, 64, 1, &out));
    CHECK(out == SENTINEL);
    out = SENTINEL;
    CHECK(!irep_exact_convert(-1, 64, 1, 8, 1, &out));
    CHECK(out == SENTINEL);

    out = SENTINEL;
    CHECK(irep_exact_convert(LLONG_MIN, 64, 0, 64, 0, &out) && out == LLONG_MIN);
    out = SENTINEL;
    CHECK(!irep_exact_convert(LLONG_MIN, 64, 0, 63, 0, &out));
    CHECK(out == SENTINEL);

    /* Invalid widths and null outputs leave the result at sentinel. */
    out = SENTINEL;
    CHECK(!irep_exact_convert(7, 0, 0, 8, 0, &out));
    CHECK(out == SENTINEL);
    out = SENTINEL;
    CHECK(!irep_exact_convert(7, 8, 0, 65, 0, &out));
    CHECK(out == SENTINEL);
    CHECK(!irep_exact_convert(7, 8, 0, 16, 0, NULL));

    /* Nonzero sign flags are truthy, matching the legacy API. */
    out = SENTINEL;
    CHECK(irep_exact_convert(-1, 8, 0, 8, 2, &out) && out == 255);
    out = SENTINEL;
    CHECK(!irep_exact_convert(-1, 8, 2, 8, 1, &out));
    CHECK(out == SENTINEL);

    printf("INTEGER_CONSUMER version=0.1.0 checks=%d failures=%d\n", checks, failures);
    return failures ? 1 : 0;
}

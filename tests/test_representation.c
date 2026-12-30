#include <integer-representation/representation.h>

#include <limits.h>
#include <stdio.h>

static long long g_checks;
static long long g_failures;
static long long g_bounds_calls;
static long long g_conversion_calls;

#define CHECK(cond)                                                          \
    do {                                                                     \
        ++g_checks;                                                          \
        if (!(cond)) {                                                       \
            ++g_failures;                                                    \
            if (g_failures <= 20) {                                          \
                fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #cond);      \
            }                                                                \
        }                                                                    \
    } while (0)

static const long long SENTINEL = 0x13579BDF2468ACE0LL;

static long long expected_unsigned_max(int width_bits) {
    CHECK(width_bits >= 1 && width_bits <= 63);
    return (long long)((1ULL << width_bits) - 1ULL);
}

/* The 132 bounds calls of the separation probe: widths 0..65, both signs. */
static void test_bounds_probe_equivalence(void) {
    for (int width = 0; width <= 65; ++width) {
        for (int u = 0; u <= 1; ++u) {
            long long lo = SENTINEL;
            long long hi = SENTINEL;
            int ok = irep_range(width, u, &lo, &hi);
            int expected_ok = (width > 0 && width <= 64 && !(width == 64 && u));
            CHECK(ok == expected_ok);
            if (expected_ok) {
                if (u) {
                    CHECK(lo == 0);
                    CHECK(hi == expected_unsigned_max(width));
                } else {
                    long long expected_lo =
                        (width == 64) ? LLONG_MIN : -(1LL << (width - 1));
                    long long expected_hi =
                        (width == 64) ? LLONG_MAX
                                     : ((1LL << (width - 1)) - 1);
                    CHECK(lo == expected_lo);
                    CHECK(hi == expected_hi);
                }
            } else {
                CHECK(lo == SENTINEL);
                CHECK(hi == SENTINEL);
            }
            ++g_bounds_calls;
        }
    }
}

/* The 6144 matrix calls plus 5 extra calls of the separation probe.
   Every source value in the matrix and the positive extra calls fits its
   declared source type. The extra negative/unsigned call intentionally
   exercises the inconsistent-input rejection. Positive values beyond source
   bounds (for example 200 with a signed 8-bit source, or 300 with an
   unsigned 8-bit source) violate the caller precondition and are not valid
   conversion cases, so they are not asserted here. */
static void test_exact_probe_equivalence(void) {
    for (int a = -128; a <= 255; ++a) {
        for (int width = 1; width <= 8; ++width) {
            for (int u = 0; u <= 1; ++u) {
                long long value = SENTINEL;
                int ok = irep_exact_convert(a, 8, a > 127,
                                                   width, u, &value);
                int mod = 1 << width;
                if (u) {
                    CHECK(ok);
                    CHECK(value == ((a % mod) + mod) % mod);
                } else {
                    int expected_ok = (a >= -(mod / 2) && a < mod / 2);
                    CHECK(ok == expected_ok);
                    if (expected_ok) CHECK(value == a);
                    else CHECK(value == SENTINEL);
                }
                ++g_conversion_calls;
            }
        }
    }

    long long value = SENTINEL;
    CHECK(!irep_exact_convert(-1, 32, 0, 64, 1, &value));
    CHECK(value == SENTINEL);
    CHECK(irep_exact_convert(LLONG_MAX, 64, 0, 64, 1, &value));
    CHECK(value == LLONG_MAX);
    value = SENTINEL;
    CHECK(!irep_exact_convert(-1, 64, 1, 8, 1, &value));
    CHECK(value == SENTINEL);
    CHECK(!irep_exact_convert(1, 0, 0, 8, 0, &value));
    CHECK(!irep_exact_convert(1, 8, 0, 65, 0, &value));
    CHECK(value == SENTINEL);
    g_conversion_calls += 5;
}

static void test_range_contract_details(void) {
    long long lo = SENTINEL;
    long long hi = SENTINEL;

    /* Width 0, negative widths, >64 and null outputs fail without writes. */
    const int bad_widths[] = {-1, 0, 65, 66, 128, INT_MIN, INT_MAX};
    for (size_t i = 0; i < sizeof(bad_widths) / sizeof(bad_widths[0]); ++i) {
        for (int u = 0; u <= 1; ++u) {
            lo = SENTINEL;
            hi = SENTINEL;
            CHECK(!irep_range(bad_widths[i], u, &lo, &hi));
            CHECK(lo == SENTINEL && hi == SENTINEL);
        }
    }
    CHECK(!irep_range(8, 0, NULL, &hi));
    CHECK(hi == SENTINEL);
    CHECK(!irep_range(8, 0, &lo, NULL));
    CHECK(lo == SENTINEL);
    CHECK(!irep_range(8, 0, NULL, NULL));
    CHECK(!irep_range(0, 0, NULL, NULL));

    /* Width 1 and every full signed width boundary. */
    CHECK(irep_range(1, 0, &lo, &hi) && lo == -1 && hi == 0);
    CHECK(irep_range(1, 1, &lo, &hi) && lo == 0 && hi == 1);
    for (int width = 2; width <= 64; ++width) {
        long long expected_lo =
            (width == 64) ? LLONG_MIN : -(1LL << (width - 1));
        long long expected_hi =
            (width == 64) ? LLONG_MAX : ((1LL << (width - 1)) - 1);
        CHECK(irep_range(width, 0, &lo, &hi));
        CHECK(lo == expected_lo && hi == expected_hi);
        if (width < 64) {
            CHECK(irep_range(width, 1, &lo, &hi));
            CHECK(lo == 0 && hi == (long long)((1ULL << width) - 1ULL));
        } else {
            lo = SENTINEL;
            hi = SENTINEL;
            CHECK(!irep_range(width, 1, &lo, &hi));
            CHECK(lo == SENTINEL && hi == SENTINEL);
        }
    }

    /* A nonzero unsigned flag keeps the original truthy interpretation. */
    CHECK(irep_range(8, 2, &lo, &hi) && lo == 0 && hi == 255);
    CHECK(irep_range(8, -1, &lo, &hi) && lo == 0 && hi == 255);
}

static void test_full_width_and_conversion_rules(void) {
    long long out = SENTINEL;

    /* Signed 64-bit is the full long long carrier. */
    CHECK(irep_exact_convert(LLONG_MIN, 64, 0, 64, 0, &out));
    CHECK(out == LLONG_MIN);
    out = SENTINEL;
    CHECK(irep_exact_convert(LLONG_MAX, 64, 0, 64, 0, &out));
    CHECK(out == LLONG_MAX);
    out = SENTINEL;
    CHECK(irep_exact_convert(LLONG_MIN, 64, 0, 64, 0, &out));
    CHECK(out == LLONG_MIN);
    out = SENTINEL;
    CHECK(irep_exact_convert(-1, 64, 0, 64, 0, &out));
    CHECK(out == -1);

    /* Signed targets: every width, both endpoints, and immediate outside. */
    for (int width = 1; width <= 64; ++width) {
        long long min = (width == 64) ? LLONG_MIN : -(1LL << (width - 1));
        long long max = (width == 64) ? LLONG_MAX
                                      : ((1LL << (width - 1)) - 1);
        out = SENTINEL;
        CHECK(irep_exact_convert(min, width, 0, width, 0, &out));
        CHECK(out == min);
        out = SENTINEL;
        CHECK(irep_exact_convert(max, width, 0, width, 0, &out));
        CHECK(out == max);
        if (width < 64) {
            out = SENTINEL;
            CHECK(!irep_exact_convert(min - 1, width + 1, 0, width, 0, &out));
            CHECK(out == SENTINEL);
            out = SENTINEL;
            CHECK(!irep_exact_convert(max + 1, width + 1, 0, width, 0, &out));
            CHECK(out == SENTINEL);
        }
    }

    /* Explicit signed narrowing/widening boundaries. */
    out = SENTINEL;
    CHECK(irep_exact_convert(-128, 16, 0, 8, 0, &out) && out == -128);
    out = SENTINEL;
    CHECK(!irep_exact_convert(-129, 16, 0, 8, 0, &out));
    CHECK(out == SENTINEL);
    out = SENTINEL;
    CHECK(irep_exact_convert(127, 16, 0, 8, 0, &out) && out == 127);
    out = SENTINEL;
    CHECK(!irep_exact_convert(128, 16, 0, 8, 0, &out));
    CHECK(out == SENTINEL);
    out = SENTINEL;
    CHECK(irep_exact_convert(-32768, 32, 0, 16, 0, &out) && out == -32768);
    out = SENTINEL;
    CHECK(!irep_exact_convert(-32769, 32, 0, 16, 0, &out));
    CHECK(out == SENTINEL);
    out = SENTINEL;
    CHECK(!irep_exact_convert(32768, 32, 0, 16, 0, &out));
    CHECK(out == SENTINEL);

    /* Unsigned narrow targets use modulo 2^width conversion. */
    out = SENTINEL;
    CHECK(irep_exact_convert(255, 32, 0, 8, 1, &out) && out == 255);
    out = SENTINEL;
    CHECK(irep_exact_convert(256, 32, 0, 8, 1, &out) && out == 0);
    out = SENTINEL;
    CHECK(irep_exact_convert(-1, 32, 0, 8, 1, &out) && out == 255);
    out = SENTINEL;
    CHECK(irep_exact_convert(-256, 32, 0, 8, 1, &out) && out == 0);
    out = SENTINEL;
    CHECK(irep_exact_convert(-257, 32, 0, 8, 1, &out) && out == 255);
    out = SENTINEL;
    CHECK(irep_exact_convert(-1, 32, 0, 1, 1, &out) && out == 1);
    out = SENTINEL;
    CHECK(irep_exact_convert(-1, 32, 0, 16, 1, &out) && out == 65535);
    out = SENTINEL;
    CHECK(irep_exact_convert(-1, 32, 0, 32, 1, &out) && out == 4294967295LL);
    out = SENTINEL;
    CHECK(irep_exact_convert(-1, 64, 0, 63, 1, &out) && out == LLONG_MAX);
    out = SENTINEL;
    CHECK(irep_exact_convert(-2, 64, 0, 63, 1, &out) && out == LLONG_MAX - 1);
    out = SENTINEL;
    CHECK(irep_exact_convert(LLONG_MIN, 64, 0, 63, 1, &out) && out == 0);

    /* Unsigned 64-bit target: only 0..LLONG_MAX fits the carrier. */
    out = SENTINEL;
    CHECK(irep_exact_convert(0, 32, 0, 64, 1, &out) && out == 0);
    out = SENTINEL;
    CHECK(irep_exact_convert(1, 32, 0, 64, 1, &out) && out == 1);
    out = SENTINEL;
    CHECK(irep_exact_convert(LLONG_MAX, 64, 0, 64, 1, &out));
    CHECK(out == LLONG_MAX);
    out = SENTINEL;
    CHECK(!irep_exact_convert(-1, 64, 0, 64, 1, &out));
    CHECK(out == SENTINEL);
    out = SENTINEL;
    CHECK(!irep_exact_convert(LLONG_MIN, 64, 0, 64, 1, &out));
    CHECK(out == SENTINEL);

    /* Unsigned-64 source: positive values are exact; negative is the
       unrepresentable sentinel and must never be masked into a value. */
    out = SENTINEL;
    CHECK(irep_exact_convert(LLONG_MAX, 64, 1, 64, 1, &out));
    CHECK(out == LLONG_MAX);
    out = SENTINEL;
    CHECK(!irep_exact_convert(-1, 64, 1, 64, 1, &out));
    CHECK(out == SENTINEL);
    out = SENTINEL;
    CHECK(!irep_exact_convert(-1, 64, 1, 64, 0, &out));
    CHECK(out == SENTINEL);
    out = SENTINEL;
    CHECK(!irep_exact_convert(-1, 64, 1, 8, 1, &out));
    CHECK(out == SENTINEL);
    out = SENTINEL;
    CHECK(!irep_exact_convert(-1, 32, 1, 8, 1, &out));
    CHECK(out == SENTINEL);
    out = SENTINEL;
    CHECK(!irep_exact_convert(-1, 32, 1, 16, 0, &out));
    CHECK(out == SENTINEL);

    /* Unsigned source values crossing sign boundaries. */
    out = SENTINEL;
    CHECK(irep_exact_convert(255, 8, 1, 16, 0, &out) && out == 255);
    out = SENTINEL;
    CHECK(!irep_exact_convert(255, 8, 1, 8, 0, &out));
    CHECK(out == SENTINEL);
    out = SENTINEL;
    CHECK(irep_exact_convert(4294967295LL, 32, 1, 32, 1, &out));
    CHECK(out == 4294967295LL);
    out = SENTINEL;
    CHECK(!irep_exact_convert(4294967295LL, 32, 1, 32, 0, &out));
    CHECK(out == SENTINEL);
    out = SENTINEL;
    CHECK(irep_exact_convert(4294967295LL, 32, 1, 64, 0, &out));
    CHECK(out == 4294967295LL);
    out = SENTINEL;
    CHECK(irep_exact_convert(4294967295LL, 32, 1, 64, 1, &out));
    CHECK(out == 4294967295LL);

    /* Width 1 conversion endpoints. */
    out = SENTINEL;
    CHECK(irep_exact_convert(-1, 8, 0, 1, 0, &out) && out == -1);
    out = SENTINEL;
    CHECK(irep_exact_convert(0, 8, 0, 1, 0, &out) && out == 0);
    out = SENTINEL;
    CHECK(!irep_exact_convert(1, 8, 0, 1, 0, &out));
    CHECK(out == SENTINEL);
    out = SENTINEL;
    CHECK(!irep_exact_convert(-2, 8, 0, 1, 0, &out));
    CHECK(out == SENTINEL);
    out = SENTINEL;
    CHECK(irep_exact_convert(2, 8, 0, 1, 1, &out) && out == 0);
}

static void test_invalid_and_unrepresentable_contract(void) {
    const int bad_from[] = {-100, -1, 0, 65, 66, INT_MIN, INT_MAX};
    const int bad_to[] = {-100, -1, 0, 65, 66, INT_MIN, INT_MAX};
    long long out = SENTINEL;

    for (size_t i = 0; i < sizeof(bad_from) / sizeof(bad_from[0]); ++i) {
        out = SENTINEL;
        CHECK(!irep_exact_convert(7, bad_from[i], 0, 8, 0, &out));
        CHECK(out == SENTINEL);
        out = SENTINEL;
        CHECK(!irep_exact_convert(7, 8, 0, bad_from[i], 0, &out));
        CHECK(out == SENTINEL);
    }
    for (size_t i = 0; i < sizeof(bad_to) / sizeof(bad_to[0]); ++i) {
        out = SENTINEL;
        CHECK(!irep_exact_convert(7, 8, 0, bad_to[i], 1, &out));
        CHECK(out == SENTINEL);
    }

    CHECK(!irep_exact_convert(7, 8, 0, 16, 0, NULL));
    out = SENTINEL;
    CHECK(!irep_exact_convert(7, 8, 0, 0, 0, &out));
    CHECK(out == SENTINEL);

    /* Missing representability must not be reported as zero or safe. */
    out = SENTINEL;
    CHECK(!irep_exact_convert(128, 16, 0, 8, 0, &out));
    CHECK(out == SENTINEL);
    out = SENTINEL;
    CHECK(!irep_exact_convert(-129, 16, 0, 8, 0, &out));
    CHECK(out == SENTINEL);
    out = SENTINEL;
    CHECK(!irep_exact_convert(32768, 32, 0, 16, 0, &out));
    CHECK(out == SENTINEL);
    out = SENTINEL;
    CHECK(!irep_exact_convert(2147483648LL, 64, 0, 32, 0, &out));
    CHECK(out == SENTINEL);

    /* Outputs on unsupported unsigned-64 range are untouched. */
    long long lo = SENTINEL;
    long long hi = SENTINEL;
    CHECK(!irep_range(64, 1, &lo, &hi));
    CHECK(lo == SENTINEL && hi == SENTINEL);

    /* Nonzero flag values remain truthy for conversion too. */
    out = SENTINEL;
    CHECK(irep_exact_convert(-1, 8, 0, 8, 2, &out) && out == 255);
    out = SENTINEL;
    CHECK(!irep_exact_convert(-1, 8, 2, 8, 1, &out));
    CHECK(out == SENTINEL);
}

int main(void) {
    test_bounds_probe_equivalence();
    test_exact_probe_equivalence();
    test_range_contract_details();
    test_full_width_and_conversion_rules();
    test_invalid_and_unrepresentable_contract();

    printf("integer_representation_test: checks=%lld failures=%lld bounds_calls=%lld "
           "conversion_calls=%lld\n",
           g_checks, g_failures, g_bounds_calls, g_conversion_calls);
    CHECK(g_bounds_calls == 132);
    CHECK(g_conversion_calls == 6149);
    if (g_failures != 0) return 1;
    if (g_bounds_calls != 132 || g_conversion_calls != 6149) return 2;
    return 0;
}

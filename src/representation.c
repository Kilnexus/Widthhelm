#include <integer-representation/representation.h>

#include <limits.h>

int irep_range(int width_bits, int is_unsigned,
                  long long *lo, long long *hi) {
    if (!lo || !hi) return 0;
    if (width_bits <= 0 || width_bits > 64) return 0;
    if (is_unsigned) {
        if (width_bits == 64) return 0;
        *lo = 0;
        *hi = (long long)((1ULL << width_bits) - 1ULL);
    } else {
        if (width_bits == 64) {
            *lo = LLONG_MIN;
            *hi = LLONG_MAX;
        } else {
            *lo = -(1LL << (width_bits - 1));
            *hi = (1LL << (width_bits - 1)) - 1;
        }
    }
    return 1;
}

int irep_exact_convert(long long value,
                          int from_width_bits, int from_unsigned,
                          int to_width_bits, int to_unsigned,
                          long long *out) {
    if (!out) return 0;
    if (from_width_bits <= 0 || from_width_bits > 64 ||
        to_width_bits <= 0 || to_width_bits > 64) return 0;

    /* An unsigned source cannot carry a negative value. Reject the
       inconsistent pair before any narrowing mask can hide it. */
    if (from_unsigned && value < 0) return 0;

    if (to_unsigned) {
        if (to_width_bits < 64) {
            unsigned long long mod = 1ULL << to_width_bits;
            unsigned long long bits = (unsigned long long)value;
            *out = (long long)(bits & (mod - 1ULL));
            return 1;
        }
        /* A full-width unsigned value above LLONG_MAX cannot be carried by
           long long. For a nonnegative long long, 0..LLONG_MAX is exact. */
        if (value < 0) return 0;
        *out = value;
        return 1;
    }

    long long min = (to_width_bits == 64) ? LLONG_MIN
                                          : -(1LL << (to_width_bits - 1));
    long long max = (to_width_bits == 64) ? LLONG_MAX
                                          : ((1LL << (to_width_bits - 1)) - 1);
    if (value < min || value > max) return 0;
    *out = value;
    return 1;
}

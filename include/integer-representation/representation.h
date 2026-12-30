/*
 * IntegerRepresentation 0.1.0 public API, published in the Widthhelm
 * repository. The repository name does not change the CMake package, header
 * path or irep_ symbol namespace. See README.md.
 */
#ifndef KILNEXUS_INTEGER_REPRESENTATION_H
#define KILNEXUS_INTEGER_REPRESENTATION_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Exact integer representation helpers.
 *
 * Values are carried in long long. Widths are bit counts in 1..64. A sign
 * flag is a boolean in the C sense: zero means signed, nonzero means
 * unsigned. The caller supplies the exact value and its source/target
 * representation; this library does not apply integer promotions, infer
 * widths from types, or perform host arithmetic on unknown values.
 *
 * Neither function writes an output on failure. A zero return means
 * "unsupported or not representable", never "the value is zero" and never a
 * safety proof. Both functions reject null output pointers.
 */

/*
 * Compute the closed interval [*lo, *hi] of values representable by a
 * two's-complement integer type with width_bits bits.
 *
 * Returns 1 and writes both outputs for signed widths 1..64 and unsigned
 * widths 1..63. Unsigned 64-bit has range [0, 2^64-1], which cannot be
 * expressed as a closed interval in the long long carrier; it returns 0 and
 * leaves outputs untouched. Invalid widths and null outputs also return 0.
 * The caller must keep an unsupported range unknown, not substitute zero.
 */
int irep_range(int width_bits, int is_unsigned,
                  long long *lo, long long *hi);

/*
 * Convert an exact source value to a target integer type.
 *
 * Caller precondition: value must already be an exact value of the source
 * type (from_width_bits, from_unsigned), and that source type must be able
 * to represent it. The function does not validate positive values that
 * exceed the source type bounds. For example, passing value=200 with
 * from_width_bits=8 and from_unsigned=0 (signed 8-bit), or value=300 with
 * from_width_bits=8 and from_unsigned=1 (unsigned 8-bit), violates this
 * precondition; such calls are not supported and callers must not make
 * them. The function also does not validate that positive values fit a
 * narrower source width.
 *
 * Inconsistent sign/value pairs with from_unsigned != 0 and value < 0 are
 * rejected for every width (return 0, *out untouched). That is an input
 * consistency check, not a substitute for the source-value precondition.
 *
 * Widths must be in 1..64. Conversion rules:
 *  - If to_unsigned is nonzero and to_width_bits < 64, the target result is
 *    the source value reduced modulo 2^to_width_bits, as in C conversion to
 *    an unsigned type. The result is in 0..2^width-1 and fits long long.
 *  - If to_unsigned is nonzero and to_width_bits == 64, only values in
 *    0..LLONG_MAX are representable in this API's signed carrier. Values
 *    above LLONG_MAX are outside the carrier and must remain unknown to the
 *    caller; they are never reported as zero or as a safe range.
 *  - If to_unsigned is zero, value must lie in the signed target interval
 *    [-2^(width-1), 2^(width-1)-1] (or [LLONG_MIN, LLONG_MAX] at width 64).
 *
 * Returns 1 and writes *out on success. Returns 0 and leaves *out unchanged
 * when a width is invalid, an output is null, from_unsigned/value is
 * inconsistent, or the exact value is not representable in the target.
 * A failed conversion must not be read as zero or as a discharged obligation.
 */
int irep_exact_convert(long long value,
                          int from_width_bits, int from_unsigned,
                          int to_width_bits, int to_unsigned,
                          long long *out);

#ifdef __cplusplus
}
#endif

#endif /* KILNEXUS_INTEGER_REPRESENTATION_H */

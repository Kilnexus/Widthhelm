# Widthhelm

Widthhelm is the repository for **IntegerRepresentation 0.1.0**, a small ISO C11
library for exact integer-representation facts. The repository name is
Widthhelm; the CMake package, target, header path, and C symbol namespace remain
`IntegerRepresentation`, `<integer-representation/representation.h>`, and
`irep_` so this publication does not break the library's existing public API.

The library is a value/range carrier: given an exact value and source/target
width and signedness, it reports whether the value is representable in the
target and, when it is, the converted value. It does not parse C, apply integer
promotions, infer widths from types, read source files, maintain allocator
state, or produce verdicts.

## Public API

The public header is
[`include/integer-representation/representation.h`](include/integer-representation/representation.h).
The implementation is [`src/representation.c`](src/representation.c) and uses
only the C11 standard library (`<limits.h>`).

```c
int irep_range(int width_bits, int is_unsigned,
               long long *lo, long long *hi);

int irep_exact_convert(long long value,
                       int from_width_bits, int from_unsigned,
                       int to_width_bits, int to_unsigned,
                       long long *out);
```

CMake usage:

```cmake
find_package(IntegerRepresentation 0.1.0 EXACT CONFIG REQUIRED)
target_link_libraries(my_tool PRIVATE IntegerRepresentation::IntegerRepresentation)
```

### Contract

- Widths are bit counts in 1..64. A sign flag has C boolean meaning: zero is
  signed, any nonzero value is unsigned. Values are carried in `long long`.
- `irep_range` computes the closed interval `[*lo, *hi]` of values representable
  by a two's-complement integer type of `width_bits` bits. Signed widths 1..64
  and unsigned widths 1..63 succeed. Unsigned 64-bit has range `[0, 2^64-1]`,
  which cannot be expressed as a closed interval in the `long long` carrier; it
  returns 0 and leaves outputs untouched. Invalid widths and null output
  pointers also return 0.
- `irep_exact_convert` converts an exact source value to a target integer type.
  Caller precondition: `value` is already an exact value of source type
  `(from_width_bits, from_unsigned)`, and that source type can represent it.
  **The function does not validate positive values that exceed source bounds**
  (for example, 200 with signed 8-bit source or 300 with unsigned 8-bit source).
  Such calls are outside the supported precondition and must not be made.
- Inconsistent pairs with `from_unsigned != 0` and `value < 0` are rejected for
  every width (return 0, output untouched). That is an input consistency check,
  not a substitute for the caller's source-value precondition.
- If the target is unsigned and its width is less than 64, the result is the
  source value reduced modulo `2^to_width_bits`, matching C conversion to an
  unsigned type. If the target is unsigned 64-bit, only values in
  `0..LLONG_MAX` are representable in this API's signed carrier; larger values
  remain outside the carrier and must stay unknown to the caller. If the target
  is signed, the value must lie in the signed target interval.
- **Failure never writes an output.** A zero return means "unsupported or not
  representable"; it never means "the value is zero", a safe interval, or a
  discharged obligation. Callers must keep unknown/absent values unknown.
- No allocation, global mutable state, I/O, or external library dependency.

## Requirements

- ISO C11 compiler.
- CMake 3.16 or newer; CTest for tests.
- Ninja 1.12.0 is used in the documented commands but is not required.
- No runtime dependencies.

Verified on Windows x86-64 with GCC 15.2.0, CMake 3.29.2, Ninja 1.12.0, and a
Release static build.

## Build, test, and install

From the repository root:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
cmake --install build --prefix <prefix>
```

The library target is `IntegerRepresentation`, with build-tree alias
`IntegerRepresentation::IntegerRepresentation`. The installed package is
`IntegerRepresentation 0.1.0` (`ExactVersion`). GNU/Clang builds use
`-Wall -Wextra -Wpedantic -Werror -pedantic-errors`; the core is ISO C11 with
extensions disabled and a static library.

## Consuming an installed prefix

```cmake
find_package(IntegerRepresentation 0.1.0 EXACT CONFIG REQUIRED)
add_executable(my_tool main.c)
target_link_libraries(my_tool PRIVATE IntegerRepresentation::IntegerRepresentation)
```

Configure with `-DCMAKE_PREFIX_PATH=<prefix>`. Installed layout:

```text
<prefix>/include/integer-representation/representation.h
<prefix>/lib/libIntegerRepresentation.a
<prefix>/lib/cmake/IntegerRepresentation/IntegerRepresentationConfig.cmake
<prefix>/lib/cmake/IntegerRepresentation/IntegerRepresentationTargets.cmake
```

The example in [`consumers/constant-consumer`](consumers/constant-consumer) uses
an installed prefix:

```sh
cmake -S consumers/constant-consumer -B build-consumer -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=<prefix>
cmake --build build-consumer
ctest --test-dir build-consumer --output-on-failure
```

## Tests

`tests/test_representation.c` reports:

```text
integer_representation_test: checks=13680 failures=0 bounds_calls=132 conversion_calls=6149
```

It exercises signed and unsigned widths, invalid widths, truthy sign flags,
the 6149-call conversion matrix, full-width boundaries, sign-boundary cases,
null outputs, and sentinel preservation on failure.

Run a single test with:

```sh
ctest --test-dir build -R '^integer_representation\.test$' --output-on-failure
```

## Limits

- No arbitrary precision, C promotions/conversion rules, type inference,
  bit-fields, target layout, source positions, diagnostics, or rule verdicts.
  Those stay with upper layers.
- The carrier is `long long`; the unsigned 64-bit full range is deliberately
  rejected rather than approximated.
- Only Windows x86-64 with GCC 15.2.0, CMake 3.29.2, Ninja 1.12.0, and a Release
  static build have been verified. MSVC, Clang, shared libraries, and other
  architectures are not verified.
- Positive values outside the source type's bounds are caller-precondition
  violations and are not diagnosed.

## License

No license has been selected for this repository. No `LICENSE` file is included.
Publication makes the source viewable; it does not by itself grant a license to
use, copy, modify, or redistribute it. No third-party code is bundled.

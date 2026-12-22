libtextparse
==================
[![CI][ci-shield]][ci-link]
[![License][license-shield]][license-link]

[ci-shield]: https://github.com/abbyssoul/libtextparse/actions/workflows/ci.yml/badge.svg
[ci-link]: https://github.com/abbyssoul/libtextparse/actions/workflows/ci.yml
[license-shield]: https://img.shields.io/badge/License-Apache%202.0-blue.svg
[license-link]: https://opensource.org/licenses/Apache-2.0

Convert text into values without allocating memory.

libtextparse is the text-to-value layer shared by [libclime](https://github.com/abbyssoul/libclime), the
command line parser, and [libkvic](https://github.com/abbyssoul/libkvic), the config parser. Both find values as
views into the caller's text and convert them with this library, so neither copies or allocates.

- **Whole text.** The whole view must be the value: `12abc`, ` 12` and `1 2` are errors, not 12. Trim first
  when whitespace is allowed.
- **No NUL terminator needed.** A `StringView` into a larger buffer parses exactly its own characters.
- **Locale independent.** Decimal integers, `0x` hexadecimal integers (`010` is ten, not octal), and
  floating-point numbers including `inf` and `nan`. Booleans are `true/false`, `yes/no`, `on/off` and `1/0`, in
  any case.
- **Range checked.** A value that does not fit the requested type is `ParseError::OutOfRange`.
- **Errors are values.** Every function returns `Result<T, Error>`; nothing throws.

# Using this library

```cpp
#include <textparse/parse.hpp>

auto const port = textparse::parse<Solace::uint16>("5640");    // Result<uint16, Error>
auto const ratio = textparse::parseFloat64("0.25");
auto const verbose = textparse::parseBool("Yes");

if (auto const split = textparse::splitFirst("key=value", "=")) {
	// (*split).head is "key", (*split).tail is "value"
}
```

See [examples/parse_value.cpp](examples/parse_value.cpp).

Note: Release builds of this family use `-Ofast`, which assumes there are no infinities or NaNs. This library is
built with `-fno-finite-math-only` so that it can parse them.


## Dependencies
This library depends on [libsolace](https://github.com/abbyssoul/libsolace) for `StringView`, `Result` and
`Error`. It is resolved by Conan; see [CONTRIBUTING.md](CONTRIBUTING.md).


# Building
The build uses [Conan 2](https://docs.conan.io/2/installation.html). libsolace is not on ConanCenter in its
current form, so export its recipe into the Conan cache once before the first build:
```shell
bash ci/export-deps.sh                 # clones the dependencies into build/deps
DEPS_SOURCE=.. bash ci/export-deps.sh  # or uses sibling checkouts
```

```shell
./configure --enable-debug --enable-sanitizer
make test        # Build and run the unit tests
make codecheck   # cpplint and cppcheck
```
To build and test the Conan package itself: `conan create . --build=missing`.


## License
Please see LICENSE file for details.


## Authors
Please see AUTHORS file for the list of contributors.

libtextparse
==================
[![CI][ci-shield]][ci-link]
[![License][license-shield]][license-link]

[ci-shield]: https://github.com/abbyssoul/libtextparse/actions/workflows/ci.yml/badge.svg
[ci-link]: https://github.com/abbyssoul/libtextparse/actions/workflows/ci.yml
[license-shield]: https://img.shields.io/badge/License-Apache%202.0-blue.svg
[license-link]: https://opensource.org/licenses/Apache-2.0

**libtextparse** converts a borrowed `Solace::StringView` to an integer, floating-point value or boolean.
[libclime](https://github.com/abbyssoul/libclime) and [libkvic](https://github.com/abbyssoul/libkvic)
use it for command-line options and configuration values. Conversion requires no allocation or NUL terminator.
The parser consumes the whole view, so `12abc`, ` 12` and `1 2` are invalid.

## Try it

Save this as `example.cpp`. It accepts a port number, reports why an invalid port failed, and returns a
nonzero exit status on failure.

```cpp
#include <textparse/parse.hpp>

#include <cstdio>

int
main(int argc, char** argv) {
	if (argc != 2) {
		std::fputs("Usage: port NUMBER\n", stderr);
		return 2;
	}

	auto const text = Solace::makeStringView(argv[1]);
	if (!text) {
		std::fputs("Port text is too long\n", stderr);
		return 1;
	}

	auto const port = textparse::parse<Solace::uint16>(*text);
	if (!port) {
		auto const code = static_cast<textparse::ParseError>(port.getError().value());
		std::fputs(code == textparse::ParseError::OutOfRange ? "Port out of range\n" : "Invalid port\n", stderr);
		return 1;
	}

	std::printf("%u\n", static_cast<unsigned>(*port));
	return 0;
}
```

`./port 5640` prints `5640` and exits with status 0. `./port 65536` prints `Port out of range` and exits with
status 1. See [parse_value.cpp](examples/parse_value.cpp) for the other supported types.

## Conversion rules

- `parse<T>` and named functions such as `parseFloat64` and `parseBool` return `Result<T, Solace::Error>`.
  Errors use `textparse::ErrorCategory` and `ParseError::Empty`, `InvalidCharacter` or `OutOfRange`.
  A nonnumeric suffix takes precedence over overflow. Formatting an error is a separate operation and may allocate.
- The input can contain up to 65,535 bytes, the full `StringView` range. Use `makeStringView(data, length)`
  at input boundaries and check its result. An embedded NUL is a character, never a terminator.
- Integers are decimal or hexadecimal with a `0x` or `0X` prefix. `010` is ten. A leading `+` is allowed,
  and signed types also accept `-`. Signed and unsigned 8-, 16-, 32- and 64-bit types are supported.
- Floating-point values accept a sign, a decimal point, an optional decimal exponent and special values
  such as `inf` and `nan`. Hexadecimal floats, whitespace and decimal commas are rejected.
  Representable subnormals are valid. Overflow and underflow beyond the representable range return `OutOfRange`.
- Booleans accept `true/false`, `yes/no`, `on/off` and `1/0`, ignoring ASCII letter case.
- `splitFirst("key=value", "=")` returns an optional pair of borrowed views, `head` and `tail`.
  The source must outlive both views.

## Toolchain support

Use C++17, C++20 or C++23 and CMake 3.15 or later. Compiler version alone does not establish library support.

| Standard library | Floating-point conversion |
| --- | --- |
| libstdc++ (GCC or Clang) | `std::from_chars` for both `float` and `double` |
| libc++ (Clang or Apple Clang) | Same overloads required in the selected SDK and runtime |
| MSVC STL | Same overloads required. Windows CI is experimental. |

CMake compiles and links a probe for both overloads. If it fails, select a newer standard library.
There is no locale-dependent `strtod` fallback or temporary 128-byte buffer.

## Build and consume with Conan 2

Use a matching Conan profile, Python, GNU Make, Bash and Ninja. Run `conan profile detect` once if you
have no default profile. In the libtextparse checkout, run the following.

```sh
bash ci/export-deps.sh
./configure --enable-debug --enable-sanitizer
make test examples
make codecheck
make doc
conan create . --build=missing -s compiler.cppstd=17
```

The export script checks out the pinned libsolace release. To use local changes instead, run
`DEPS_SOURCE=.. bash ci/export-deps.sh`. Code checks use cpplint and Cppcheck. Documentation uses Doxygen.
Set `CPPSTD=20` or `CPPSTD=23` on the Make command line to switch standards.

For a consumer, replace `VERSION` with the exact version printed by `conan create` in the
following `conanfile.txt`. Development versions include the commit count and hash.

```ini
[requires]
libtextparse/VERSION

[generators]
CMakeDeps
CMakeToolchain
```

Use the following `CMakeLists.txt` beside `example.cpp`.

```cmake
cmake_minimum_required(VERSION 3.15)
project(port_example LANGUAGES CXX)
find_package(libtextparse CONFIG REQUIRED)
add_executable(port example.cpp)
target_link_libraries(port PRIVATE libtextparse::libtextparse)
```

```sh
conan install . -of build --build=missing -s compiler.cppstd=17
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=conan_toolchain.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/port 5640
```

A standalone install also exports the CMake target. Include both install prefixes in `CMAKE_PREFIX_PATH`.
For pkg-config, configure both libraries with `--enable-pkgconfig` and add their `lib/pkgconfig` directories
to `PKG_CONFIG_PATH`.

## License
Please see LICENSE file for details.


## Authors
Please see AUTHORS file for the list of contributors.

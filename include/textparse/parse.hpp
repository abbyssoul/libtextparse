/*
*  Copyright 2026 Ivan Ryabov
*
*  Licensed under the Apache License, Version 2.0 (the "License");
*  you may not use this file except in compliance with the License.
*  You may obtain a copy of the License at
*
*      http://www.apache.org/licenses/LICENSE-2.0
*
*  Unless required by applicable law or agreed to in writing, software
*  distributed under the License is distributed on an "AS IS" BASIS,
*  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
*  See the License for the specific language governing permissions and
*  limitations under the License.
*/
/*******************************************************************************
 * libtextparse
 *	@file		textparse/parse.hpp
 *	@brief		Exact, allocation-free conversion of text into typed values
 ******************************************************************************/
#pragma once
#ifndef TEXTPARSE_PARSE_HPP
#define TEXTPARSE_PARSE_HPP

#include <solace/atom.hpp>
#include <solace/error.hpp>
#include <solace/optional.hpp>
#include <solace/result.hpp>
#include <solace/stringView.hpp>
#include <solace/types.hpp>

#include <concepts>


namespace textparse {

/// Alias for the error type used throughout the library.
using Error = Solace::Error;

/// Alias for the result type used throughout the library.
template <typename T>
using Result = Solace::Result<T, Error>;

/// Error category of parsing errors.
inline constexpr Solace::AtomValue ErrorCategory = Solace::atom("textprs");

/// Why a text could not be converted into a value.
enum class ParseError : int {
	Empty = 1,  ///< The text is empty.
	InvalidCharacter,  ///< The text is not a value of the requested type, as a whole.
	OutOfRange,  ///< The text is a number, but the requested type can not represent it.
};

/**
 * Make an error of the text parsing category.
 * @param code Error code.
 * @param tag A string literal naming the operation that failed.
 * @return The error value.
 */
[[nodiscard]]
Error makeParseError(ParseError code, Solace::StringView tag) noexcept;


/**
 * Every parse function converts the **whole** text into a value. Nothing is skipped: leading or trailing
 * whitespace, a trailing unit or a second value make the text invalid. Trim the text first when that is wanted.
 * The text need not be NUL-terminated, so a view into a larger buffer parses exactly its own characters.
 * The functions never allocate memory and do not depend on the current locale.
 *
 * Integers are decimal with an optional sign ('-' only for signed types, '+' for any), or hexadecimal with a
 * `0x`/`0X` prefix. A leading zero does not mean octal: "010" is ten.
 * Floating point numbers use '.' as the decimal separator, an optional exponent, and `inf`/`nan`.
 * Both signs are accepted. Hexadecimal floats are rejected. Representable subnormals are valid.
 * An invalid character anywhere takes precedence over overflow or underflow.
 * The full StringView length is supported, up to 65,535 bytes.
 * Booleans are `true`/`false`, `yes`/`no`, `on`/`off` and `1`/`0`, in any letter case.
 */
[[nodiscard]] Result<bool> parseBool(Solace::StringView text) noexcept;

[[nodiscard]] Result<Solace::int8> parseInt8(Solace::StringView text) noexcept;
[[nodiscard]] Result<Solace::int16> parseInt16(Solace::StringView text) noexcept;
[[nodiscard]] Result<Solace::int32> parseInt32(Solace::StringView text) noexcept;
[[nodiscard]] Result<Solace::int64> parseInt64(Solace::StringView text) noexcept;

[[nodiscard]] Result<Solace::uint8> parseUInt8(Solace::StringView text) noexcept;
[[nodiscard]] Result<Solace::uint16> parseUInt16(Solace::StringView text) noexcept;
[[nodiscard]] Result<Solace::uint32> parseUInt32(Solace::StringView text) noexcept;
[[nodiscard]] Result<Solace::uint64> parseUInt64(Solace::StringView text) noexcept;

[[nodiscard]] Result<Solace::float32> parseFloat32(Solace::StringView text) noexcept;
[[nodiscard]] Result<Solace::float64> parseFloat64(Solace::StringView text) noexcept;


/// Types supported by textparse::parse<T>.
template <typename T>
concept Parsable =
	std::same_as<T, bool> ||
	std::same_as<T, Solace::int8> || std::same_as<T, Solace::int16> ||
	std::same_as<T, Solace::int32> || std::same_as<T, Solace::int64> ||
	std::same_as<T, Solace::uint8> || std::same_as<T, Solace::uint16> ||
	std::same_as<T, Solace::uint32> || std::same_as<T, Solace::uint64> ||
	std::same_as<T, Solace::float32> || std::same_as<T, Solace::float64>;


/**
 * Convert text into a value of type T. Generic code's entry point to the functions above.
 * @tparam T One of bool, int8 to int64, uint8 to uint64, float32 or float64.
 */
template <Parsable T>
[[nodiscard]]
inline Result<T> parse(Solace::StringView text) noexcept {
	if constexpr (std::same_as<T, bool>) {
		return parseBool(text);
	} else if constexpr (std::same_as<T, Solace::int8>) {
		return parseInt8(text);
	} else if constexpr (std::same_as<T, Solace::int16>) {
		return parseInt16(text);
	} else if constexpr (std::same_as<T, Solace::int32>) {
		return parseInt32(text);
	} else if constexpr (std::same_as<T, Solace::int64>) {
		return parseInt64(text);
	} else if constexpr (std::same_as<T, Solace::uint8>) {
		return parseUInt8(text);
	} else if constexpr (std::same_as<T, Solace::uint16>) {
		return parseUInt16(text);
	} else if constexpr (std::same_as<T, Solace::uint32>) {
		return parseUInt32(text);
	} else if constexpr (std::same_as<T, Solace::uint64>) {
		return parseUInt64(text);
	} else if constexpr (std::same_as<T, Solace::float32>) {
		return parseFloat32(text);
	} else {
		return parseFloat64(text);
	}
}


/// The two parts of a text split around a delimiter. Both borrow from the split text.
struct Split {
	Solace::StringView head;  ///< Text before the delimiter.
	Solace::StringView tail;  ///< Text after the delimiter.
};

/**
 * Split a text at the first occurrence of a delimiter, as in `name=value` or `key: value`.
 * @param text The text to split.
 * @param delimiter The delimiter to look for. An empty delimiter never matches.
 * @return Head and tail around the first delimiter, without the delimiter, or none if the text has no delimiter.
 */
[[nodiscard]]
Solace::Optional<Split> splitFirst(Solace::StringView text, Solace::StringView delimiter) noexcept;

}  // End of namespace textparse
#endif  // TEXTPARSE_PARSE_HPP

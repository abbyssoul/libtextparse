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
 *	@file		parse.cpp
 *	@brief		Exact, allocation-free conversion of text into typed values
 ******************************************************************************/
#include "textparse/parse.hpp"

#include <cerrno>
#include <cstdlib>  // strtof, strtod
#include <cstring>  // memcpy
#include <limits>
#include <type_traits>

#if __has_include(<charconv>)
#include <charconv>  // std::from_chars
#endif


using namespace textparse;
using Solace::float32;
using Solace::float64;
using Solace::int8;
using Solace::int16;
using Solace::int32;
using Solace::int64;
using Solace::none;
using Solace::Ok;
using Solace::Optional;
using Solace::StringView;
using Solace::uint8;
using Solace::uint16;
using Solace::uint32;
using Solace::uint64;


namespace /* anonymous */ {

using size_type = StringView::size_type;


constexpr int
digitValue(char c) noexcept {
	if (c >= '0' && c <= '9') {
		return c - '0';
	}
	if (c >= 'a' && c <= 'f') {
		return c - 'a' + 10;
	}
	if (c >= 'A' && c <= 'F') {
		return c - 'A' + 10;
	}

	return -1;
}


/// Words accepted as boolean values, in lower case.
char const* const TrueWords[] = {"true", "yes", "on", "1"};
char const* const FalseWords[] = {"false", "no", "off", "0"};


constexpr char
toLower(char c) noexcept {
	return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
}


bool
equalsIgnoreCase(StringView text, StringView lowerCaseWord) noexcept {
	if (text.size() != lowerCaseWord.size()) {
		return false;
	}

	for (size_type i = 0; i < text.size(); ++i) {
		if (toLower(text.data()[i]) != lowerCaseWord.data()[i]) {
			return false;
		}
	}

	return true;
}


template <typename T>
Result<T>
parseInteger(StringView text, StringView tag) noexcept {
	static_assert(std::is_integral_v<T>, "parseInteger() parses integral types only");

	if (text.empty()) {
		return makeParseError(ParseError::Empty, tag);
	}

	auto const* const data = text.data();
	auto const size = text.size();
	size_type i = 0;

	bool negative = false;
	if (data[0] == '+' || data[0] == '-') {
		negative = (data[0] == '-');
		i += 1;
		if constexpr (std::is_unsigned_v<T>) {
			if (negative) {
				return makeParseError(ParseError::InvalidCharacter, tag);
			}
		}
	}

	uint64 base = 10;
	if (i + 2 < size && data[i] == '0' && (data[i + 1] == 'x' || data[i + 1] == 'X')) {
		base = 16;
		i += 2;
	}

	if (i == size) {  // A sign or a prefix without digits
		return makeParseError(ParseError::InvalidCharacter, tag);
	}

	// The largest magnitude the text may have: one more than the maximum for a negative signed value.
	auto const limit = negative
			? static_cast<uint64>(std::numeric_limits<T>::max()) + 1
			: static_cast<uint64>(std::numeric_limits<T>::max());

	uint64 value = 0;
	bool overflow = false;
	for (; i < size; ++i) {
		auto const digit = digitValue(data[i]);
		if (digit < 0 || static_cast<uint64>(digit) >= base) {
			return makeParseError(ParseError::InvalidCharacter, tag);
		}

		auto const udigit = static_cast<uint64>(digit);
		if (overflow || value > (limit - udigit) / base) {
			overflow = true;  // Keep checking: an invalid character takes precedence over the range.
			continue;
		}

		value = value * base + udigit;
	}

	if (overflow) {
		return makeParseError(ParseError::OutOfRange, tag);
	}

	if (negative && value != 0) {
		// -(value - 1) - 1 does not overflow, even for the smallest value of T.
		return Ok(static_cast<T>(-static_cast<int64>(value - 1) - 1));
	}

	return Ok(static_cast<T>(value));
}


template <typename T>
Result<T>
parseFloating(StringView text, StringView tag) noexcept {
	if (text.empty()) {
		return makeParseError(ParseError::Empty, tag);
	}

	auto const* first = text.data();
	auto const* const last = text.data() + text.size();
	if (*first == '+') {  // Accepted for symmetry with integers. std::from_chars does not take a '+'.
		first += 1;
		if (first == last || *first == '-' || *first == '+') {
			return makeParseError(ParseError::InvalidCharacter, tag);
		}
	}

// TEXTPARSE_USE_STRTOD forces the fallback below, to test it where std::from_chars is available.
#if defined(__cpp_lib_to_chars) && __cpp_lib_to_chars >= 201611L && !defined(TEXTPARSE_USE_STRTOD)
	T value{};
	auto const [end, ec] = std::from_chars(first, last, value);
	if (ec == std::errc::result_out_of_range) {
		return makeParseError(ParseError::OutOfRange, tag);
	}
	if (ec != std::errc{} || end != last) {
		return makeParseError(ParseError::InvalidCharacter, tag);
	}

	return Ok(value);
#else
	// No floating point std::from_chars (as in older libc++): strtod needs a NUL-terminated copy.
	// strtod skips leading whitespace and reads hexadecimal floats: reject both to match std::from_chars.
	char buffer[128];
	auto const size = static_cast<size_t>(last - first);
	if (size >= sizeof(buffer) || *first == ' ' || *first == '\t' || *first == '\n' || *first == '\r' ||
		(size > 1 && first[0] == '0' && (first[1] == 'x' || first[1] == 'X'))) {
		return makeParseError(ParseError::InvalidCharacter, tag);
	}
	memcpy(buffer, first, size);
	buffer[size] = 0;

	errno = 0;
	char* end = nullptr;
	T value{};
	if constexpr (std::is_same_v<T, float32>) {
		value = strtof(buffer, &end);
	} else {
		value = strtod(buffer, &end);
	}

	if (end != buffer + size) {
		return makeParseError(ParseError::InvalidCharacter, tag);
	}
	if (errno == ERANGE) {
		return makeParseError(ParseError::OutOfRange, tag);
	}

	return Ok(value);
#endif
}

}  // anonymous namespace


Result<bool>
textparse::parseBool(StringView text) noexcept {
	if (text.empty()) {
		return makeParseError(ParseError::Empty, "parseBool()");
	}

	for (auto const* word : TrueWords) {
		if (equalsIgnoreCase(text, StringView{word})) {
			return Ok(true);
		}
	}
	for (auto const* word : FalseWords) {
		if (equalsIgnoreCase(text, StringView{word})) {
			return Ok(false);
		}
	}

	return makeParseError(ParseError::InvalidCharacter, "parseBool()");
}


Result<int8> textparse::parseInt8(StringView text) noexcept { return parseInteger<int8>(text, "parseInt8()"); }
Result<int16> textparse::parseInt16(StringView text) noexcept { return parseInteger<int16>(text, "parseInt16()"); }
Result<int32> textparse::parseInt32(StringView text) noexcept { return parseInteger<int32>(text, "parseInt32()"); }
Result<int64> textparse::parseInt64(StringView text) noexcept { return parseInteger<int64>(text, "parseInt64()"); }

Result<uint8> textparse::parseUInt8(StringView text) noexcept { return parseInteger<uint8>(text, "parseUInt8()"); }
Result<uint16>
textparse::parseUInt16(StringView text) noexcept {
	return parseInteger<uint16>(text, "parseUInt16()");
}
Result<uint32>
textparse::parseUInt32(StringView text) noexcept {
	return parseInteger<uint32>(text, "parseUInt32()");
}
Result<uint64>
textparse::parseUInt64(StringView text) noexcept {
	return parseInteger<uint64>(text, "parseUInt64()");
}

Result<float32>
textparse::parseFloat32(StringView text) noexcept {
	return parseFloating<float32>(text, "parseFloat32()");
}
Result<float64>
textparse::parseFloat64(StringView text) noexcept {
	return parseFloating<float64>(text, "parseFloat64()");
}


Optional<Split>
textparse::splitFirst(StringView text, StringView delimiter) noexcept {
	if (delimiter.empty()) {
		return none;
	}

	auto const maybeIndex = text.indexOf(delimiter);
	if (!maybeIndex) {
		return none;
	}

	auto const index = *maybeIndex;

	return Split{text.substring(0, index), text.substring(index + delimiter.size())};
}

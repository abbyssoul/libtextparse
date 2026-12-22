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
#include <textparse/parse.hpp>  // Functions being tested

#include <solace/output_utils.hpp>

#include <gtest/gtest.h>

#include <initializer_list>
#include <limits>


using namespace textparse;
using Solace::float32;
using Solace::float64;
using Solace::int8;
using Solace::int16;
using Solace::int32;
using Solace::int64;
using Solace::StringView;
using Solace::uint8;
using Solace::uint32;
using Solace::uint64;


namespace {

template <typename T>
void expectError(Result<T> const& result, ParseError code) {
	ASSERT_TRUE(result.isError());
	EXPECT_EQ(ErrorCategory, result.getError().domain());
	EXPECT_EQ(static_cast<int>(code), result.getError().value());
}

}  // anonymous namespace


TEST(TestParseInteger, decimal) {
	EXPECT_EQ(0, parseInt32("0").unwrap());
	EXPECT_EQ(42, parseInt32("42").unwrap());
	EXPECT_EQ(42, parseInt32("+42").unwrap());
	EXPECT_EQ(-42, parseInt32("-42").unwrap());
	EXPECT_EQ(0, parseInt32("-0").unwrap());
	EXPECT_EQ(10, parseInt32("010").unwrap());  // Not octal
}

TEST(TestParseInteger, hexadecimal) {
	EXPECT_EQ(255U, parseUInt32("0xff").unwrap());
	EXPECT_EQ(255U, parseUInt32("0XFF").unwrap());
	EXPECT_EQ(-16, parseInt32("-0x10").unwrap());
	expectError(parseUInt32("0x"), ParseError::InvalidCharacter);
	expectError(parseUInt32("0xg"), ParseError::InvalidCharacter);
}

TEST(TestParseInteger, limits) {
	EXPECT_EQ(std::numeric_limits<int8>::min(), parseInt8("-128").unwrap());
	EXPECT_EQ(std::numeric_limits<int8>::max(), parseInt8("127").unwrap());
	expectError(parseInt8("128"), ParseError::OutOfRange);
	expectError(parseInt8("-129"), ParseError::OutOfRange);
	EXPECT_EQ(255U, parseUInt8("255").unwrap());
	expectError(parseUInt8("256"), ParseError::OutOfRange);

	EXPECT_EQ(std::numeric_limits<int64>::min(), parseInt64("-9223372036854775808").unwrap());
	EXPECT_EQ(std::numeric_limits<int64>::max(), parseInt64("9223372036854775807").unwrap());
	expectError(parseInt64("9223372036854775808"), ParseError::OutOfRange);
	EXPECT_EQ(std::numeric_limits<uint64>::max(), parseUInt64("18446744073709551615").unwrap());
	EXPECT_EQ(std::numeric_limits<uint64>::max(), parseUInt64("0xFFFFFFFFFFFFFFFF").unwrap());
	expectError(parseUInt64("18446744073709551616"), ParseError::OutOfRange);
	expectError(parseUInt64("99999999999999999999999999"), ParseError::OutOfRange);
}

TEST(TestParseInteger, wholeTextMustBeANumber) {
	expectError(parseInt32(""), ParseError::Empty);
	expectError(parseInt32("-"), ParseError::InvalidCharacter);
	expectError(parseInt32("+"), ParseError::InvalidCharacter);
	expectError(parseInt32("12abc"), ParseError::InvalidCharacter);
	expectError(parseInt32(" 12"), ParseError::InvalidCharacter);
	expectError(parseInt32("12 "), ParseError::InvalidCharacter);
	expectError(parseInt32("1.5"), ParseError::InvalidCharacter);
	expectError(parseInt32("--1"), ParseError::InvalidCharacter);
	expectError(parseUInt32("-1"), ParseError::InvalidCharacter);
	// An invalid character is reported even after the value has overflowed.
	expectError(parseUInt8("99999x"), ParseError::InvalidCharacter);
}

TEST(TestParseInteger, viewIntoLargerBufferParsesOnlyItsCharacters) {
	auto const text = StringView{"12,34"};
	EXPECT_EQ(12, parseInt32(text.substring(0, 2)).unwrap());
	EXPECT_EQ(34, parseInt32(text.substring(3)).unwrap());
	expectError(parseInt32(text), ParseError::InvalidCharacter);
}

TEST(TestParseFloat, values) {
	EXPECT_DOUBLE_EQ(1.5, parseFloat64("1.5").unwrap());
	EXPECT_DOUBLE_EQ(-1.5, parseFloat64("-1.5").unwrap());
	EXPECT_DOUBLE_EQ(1.5, parseFloat64("+1.5").unwrap());
	EXPECT_DOUBLE_EQ(1500.0, parseFloat64("1.5e3").unwrap());
	EXPECT_DOUBLE_EQ(3.0, parseFloat64("3").unwrap());
	EXPECT_FLOAT_EQ(0.25F, parseFloat32("0.25").unwrap());
	EXPECT_EQ(std::numeric_limits<float64>::infinity(), parseFloat64("inf").unwrap());
}

TEST(TestParseFloat, wholeTextMustBeANumber) {
	expectError(parseFloat64(""), ParseError::Empty);
	expectError(parseFloat64("1.5x"), ParseError::InvalidCharacter);
	expectError(parseFloat64(" 1.5"), ParseError::InvalidCharacter);
	expectError(parseFloat64("+"), ParseError::InvalidCharacter);
	expectError(parseFloat64("+-1"), ParseError::InvalidCharacter);
	expectError(parseFloat64("1,5"), ParseError::InvalidCharacter);

	auto const text = StringView{"1.5,2.5"};
	EXPECT_DOUBLE_EQ(1.5, parseFloat64(text.substring(0, 3)).unwrap());
	EXPECT_DOUBLE_EQ(2.5, parseFloat64(text.substring(4)).unwrap());
}

TEST(TestParseFloat, outOfRange) {
	expectError(parseFloat32("1e300"), ParseError::OutOfRange);
	expectError(parseFloat64("1e999"), ParseError::OutOfRange);
}

TEST(TestParseBool, words) {
	for (auto word : {"true", "TRUE", "True", "yes", "on", "1"}) {
		EXPECT_TRUE(parseBool(StringView{word}).unwrap()) << word;
	}
	for (auto word : {"false", "FALSE", "no", "Off", "0"}) {
		EXPECT_FALSE(parseBool(StringView{word}).unwrap()) << word;
	}
}

TEST(TestParseBool, prefixesAreNotWords) {
	expectError(parseBool(""), ParseError::Empty);
	for (auto word : {"t", "tru", "truest", "f", "n", "2", "yess", " true"}) {
		expectError(parseBool(StringView{word}), ParseError::InvalidCharacter);
	}
}

TEST(TestParse, genericEntryPoint) {
	EXPECT_EQ(7, parse<int16>("7").unwrap());
	EXPECT_TRUE(parse<bool>("yes").unwrap());
	EXPECT_DOUBLE_EQ(2.5, parse<float64>("2.5").unwrap());
}

TEST(TestSplitFirst, splitsAtFirstDelimiter) {
	auto const maybeSplit = splitFirst("name=value=more", "=");
	ASSERT_TRUE(maybeSplit.isSome());
	EXPECT_EQ(StringView{"name"}, (*maybeSplit).head);
	EXPECT_EQ(StringView{"value=more"}, (*maybeSplit).tail);
}

TEST(TestSplitFirst, multiCharacterDelimiterAndEdges) {
	auto const split = splitFirst("key: value", ": ");
	ASSERT_TRUE(split.isSome());
	EXPECT_EQ(StringView{"key"}, (*split).head);
	EXPECT_EQ(StringView{"value"}, (*split).tail);

	auto const trailing = splitFirst("key=", "=");
	ASSERT_TRUE(trailing.isSome());
	EXPECT_TRUE((*trailing).tail.empty());

	EXPECT_TRUE(splitFirst("no delimiter", "=").isNone());
	EXPECT_TRUE(splitFirst("a=b", "").isNone());
}

TEST(TestParseError, hasAMessage) {
	auto const result = parseInt32("x");
	ASSERT_TRUE(result.isError());
	EXPECT_FALSE(result.getError().toString().empty());
}

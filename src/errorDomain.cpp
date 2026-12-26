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
 *	@file		errorDomain.cpp
 *	@brief		Error domain of text parsing errors
 ******************************************************************************/
#include "textparse/parse.hpp"

#include <solace/errorDomain.hpp>
#include <solace/string.hpp>

#include <utility>  // std::to_underlying


using namespace textparse;
using Solace::ErrorDomain;
using Solace::String;
using Solace::StringLiteral;
using Solace::StringView;


namespace /* anonymous */ {

struct ParseErrorDomain final : public ErrorDomain {

	StringView name() const noexcept override { return "text parsing"; }

	String message(int errorCode) const noexcept override {
		return Solace::makeString(codeToMessage(static_cast<ParseError>(errorCode)));
	}

	static StringLiteral codeToMessage(ParseError code) noexcept {
		switch (code) {
		case ParseError::Empty:				return "empty text";
		case ParseError::InvalidCharacter:	return "text is not a valid value";
		case ParseError::OutOfRange:		return "value is out of range";
		}

		return "unknown error";
	}
};

ParseErrorDomain parseErrorDomain{};

auto const parseErrorDomainRegistration = Solace::registerErrorDomain(ErrorCategory, parseErrorDomain);

}  // anonymous namespace


Error
textparse::makeParseError(ParseError code, StringView tag) noexcept {
	return Error{ErrorCategory, std::to_underlying(code), tag};
}

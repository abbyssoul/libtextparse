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
 * libtextparse example: parse_value
 *	@file		parse_value.cpp
 *	@brief		Parse command line arguments as a value of the given type.
 *
 *	Usage: parse_value <bool|int64|uint64|float64> <text>...
 ******************************************************************************/
#include <textparse/parse.hpp>

#include <solace/output_utils.hpp>

#include <cstdlib>  // EXIT_SUCCESS/EXIT_FAILURE
#include <iostream>


using namespace Solace;

template <typename T>
int
printAll(int argc, char const* const* argv) {
	auto status = EXIT_SUCCESS;
	for (int i = 2; i < argc; ++i) {
		auto const input = makeStringView(argv[i]);
		if (!input) {
			std::cerr << "Input exceeds " << StringView::MaxSize << " bytes\n";
			status = EXIT_FAILURE;
			continue;
		}
		auto const text	  = *input;
		auto const result = textparse::parse<T>(text);
		if (result) {
			std::cout << text << " -> " << *result << '\n';
		} else {
			std::cout << text << " -> error: " << result.getError() << '\n';
			status = EXIT_FAILURE;
		}
	}

	return status;
}


int
main(int argc, char const* const* argv) {
	if (argc < 3) {
		std::cerr << "Usage: " << argv[0] << " <bool|int64|uint64|float64> <text>...\n";
		return EXIT_FAILURE;
	}

	auto const input = makeStringView(argv[1]);
	if (!input) {
		std::cerr << "Type name is too long\n";
		return EXIT_FAILURE;
	}
	auto const type = *input;
	if (type == StringView{"bool"}) {
		return printAll<bool>(argc, argv);
	}
	if (type == StringView{"int64"}) {
		return printAll<int64>(argc, argv);
	}
	if (type == StringView{"uint64"}) {
		return printAll<uint64>(argc, argv);
	}
	if (type == StringView{"float64"}) {
		return printAll<float64>(argc, argv);
	}

	std::cerr << "Unknown type: " << type << '\n';

	return EXIT_FAILURE;
}

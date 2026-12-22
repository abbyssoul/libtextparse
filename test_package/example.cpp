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
#include <textparse/parse.hpp>

#include <cstdlib>  // EXIT_SUCCESS/EXIT_FAILURE


int main() {
	auto const port = textparse::parseUInt16("8080");
	auto const verbose = textparse::parseBool("yes");

	return (port.isOk() && *port == 8080 && verbose.isOk() && *verbose) ? EXIT_SUCCESS : EXIT_FAILURE;
}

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

#include <gtest/gtest.h>

#include <cstdlib>
#include <new>


namespace {

// Only compare snapshots taken on the parsing thread, outside GTest assertions and error formatting.
thread_local std::size_t allocationCount{};

void*
allocate(std::size_t size) noexcept {
	++allocationCount;
	return std::malloc(size ? size : 1);
}

}  // namespace


#if defined(TEXTPARSE_WRAP_MALLOC)
// Also cover calls to malloc in statically linked objects, including Solace's heap manager.
extern "C" void* __real_malloc(std::size_t size);

extern "C" void*
__wrap_malloc(std::size_t size) {
	++allocationCount;
	return __real_malloc(size);
}
#endif


void*
operator new (std::size_t size) {
	if (auto* p = allocate(size)) {
		return p;
	}
	throw std::bad_alloc{};
}

void*
operator new[] (std::size_t size) {
	return operator new (size);
}

void*
operator new (std::size_t size, std::nothrow_t const&) noexcept {
	return allocate(size);
}

void*
operator new[] (std::size_t size, std::nothrow_t const&) noexcept {
	return allocate(size);
}

void
operator delete (void* p) noexcept {
	std::free(p);
}
void
operator delete[] (void* p) noexcept {
	std::free(p);
}
void
operator delete (void* p, std::size_t) noexcept {
	std::free(p);
}
void
operator delete[] (void* p, std::size_t) noexcept {
	std::free(p);
}
void
operator delete (void* p, std::nothrow_t const&) noexcept {
	std::free(p);
}
void
operator delete[] (void* p, std::nothrow_t const&) noexcept {
	std::free(p);
}


TEST(TestNoAllocation, successfulParsing) {
	using namespace textparse;
	auto const before	= allocationCount;
	auto const integer	= parseInt64("-9223372036854775808");
	auto const floating = parseFloat32("+1.25e-3");
	auto const small	= parseFloat64("4.9406564584124654e-324");
	auto const boolean	= parseBool("YeS");
	auto const split	= splitFirst("name=value", "=");
	auto const after	= allocationCount;

	EXPECT_TRUE(integer && floating && small && boolean && split);
	EXPECT_EQ(before, after);
}


TEST(TestNoAllocation, errorsBeforeFormatting) {
	using namespace textparse;
	auto const before	= allocationCount;
	auto const integer	= parseUInt64("18446744073709551616");
	auto const floating = parseFloat32("1e1000");
	auto const junk		= parseFloat64("1e999x");
	auto const boolean	= parseBool("invalid");
	auto const empty	= parseInt8("");
	auto const after	= allocationCount;

	EXPECT_TRUE(!integer && !floating && !junk && !boolean && !empty);
	EXPECT_EQ(before, after);
}

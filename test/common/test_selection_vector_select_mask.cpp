////////////////////////////////////////////////////////////////////////////////
/// DISCLAIMER
///
/// Copyright 2026 SereneDB GmbH, Berlin, Germany
///
/// Licensed under the Apache License, Version 2.0 (the "License");
/// you may not use this file except in compliance with the License.
/// You may obtain a copy of the License at
///
///     http://www.apache.org/licenses/LICENSE-2.0
///
/// Unless required by applicable law or agreed to in writing, software
/// distributed under the License is distributed on an "AS IS" BASIS,
/// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
/// See the License for the specific language governing permissions and
/// limitations under the License.
///
/// Copyright holder is SereneDB GmbH, Berlin, Germany
////////////////////////////////////////////////////////////////////////////////

#include "catch.hpp"
#include "duckdb/common/types/selection_vector.hpp"

using namespace duckdb; // NOLINT

TEST_CASE("A mask selects every row of a selection sized to the row count", "[selection_vector]") {
	constexpr sel_t UNTOUCHED = 0xFFFFFFFF;
	const uint64_t mask = 0x1F;
	sel_t input_rows[] = {10, 12, 14, 16, 18};
	const SelectionVector input(input_rows, 5);
	const SelectionVector *sources[] = {nullptr, &input};
	for (const auto *source : sources) {
		sel_t buffer[8];
		for (auto &entry : buffer) {
			entry = UNTOUCHED;
		}
		SelectionVector rows(buffer, 5);
		REQUIRE(rows.SelectMask(&mask, 5, source) == 5);
		for (idx_t i = 0; i < 5; i++) {
			REQUIRE(buffer[i] == (source ? 10 + 2 * i : i));
		}
		for (idx_t i = 5; i < 8; i++) {
			REQUIRE(buffer[i] == UNTOUCHED);
		}
	}
}

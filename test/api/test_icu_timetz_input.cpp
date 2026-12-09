#include "catch.hpp"
#include "duckdb/common/types/date.hpp"
#include "duckdb/common/types/time.hpp"
#include "duckdb/common/types/timestamp.hpp"
#include "icu-datefunc.hpp"

using namespace duckdb;

TEST_CASE("A time without a date takes its zone's offset at that time today", "[icu]") {
	auto berlin = datetime::TimeZone::TryCreate("Europe/Berlin");
	REQUIRE(berlin);
	const int64_t half_hour_before_summer_time = 1711845000000;
	const auto today = ICUDateFunc::LocalToday(*berlin, half_hour_before_summer_time);
	REQUIRE(today == Timestamp::FromDatetime(Date::FromDate(2024, 3, 31), dtime_t(0)));

	int32_t offset;
	const timestamp_t noon(today.value + Time::FromTime(12, 0, 0).value);
	REQUIRE(ICUDateFunc::TryGetTimeTZInputOffset(*berlin, "", noon, false, offset));
	REQUIRE(offset == 2 * Interval::SECS_PER_HOUR);
	const timestamp_t one(today.value + Time::FromTime(1, 0, 0).value);
	REQUIRE(ICUDateFunc::TryGetTimeTZInputOffset(*berlin, "", one, false, offset));
	REQUIRE(offset == Interval::SECS_PER_HOUR);
	REQUIRE(!ICUDateFunc::TryGetTimeTZInputOffset(*berlin, "Europe/Berlin", noon, false, offset));
	REQUIRE(ICUDateFunc::TryGetTimeTZInputOffset(*berlin, "Europe/Berlin", noon, true, offset));
	REQUIRE(offset == 2 * Interval::SECS_PER_HOUR);
}

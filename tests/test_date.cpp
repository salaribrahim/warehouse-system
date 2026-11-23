#include <gtest/gtest.h>

#include <stdexcept>

#include "Date.h"

TEST(DateTest, ReadsAndWritesTextFormat) {
    Date date = Date::fromString("2026-11-23");

    EXPECT_EQ(date.year(), 2026);
    EXPECT_EQ(date.month(), 11);
    EXPECT_EQ(date.day(), 23);
    EXPECT_EQ(date.toString(), "2026-11-23");
}

TEST(DateTest, RejectsInvalidDates) {
    EXPECT_THROW(Date::fromString("2026-13-01"), std::invalid_argument);  // month 13
    EXPECT_THROW(Date::fromString("2026-02-30"), std::invalid_argument);  // 30 February
    EXPECT_THROW(Date::fromString("23-11-2026"), std::invalid_argument);  // wrong order
    EXPECT_THROW(Date::fromString("hello"), std::invalid_argument);
}

TEST(DateTest, KnowsLeapYears) {
    EXPECT_NO_THROW(Date(2028, 2, 29));                   // 2028 is a leap year
    EXPECT_THROW(Date(2026, 2, 29), std::invalid_argument);  // 2026 is not
}

TEST(DateTest, AddDaysCrossesMonthsAndYears) {
    EXPECT_EQ(Date(2026, 11, 23).addDays(7), Date(2026, 11, 30));
    EXPECT_EQ(Date(2026, 11, 28).addDays(7), Date(2026, 12, 5));
    EXPECT_EQ(Date(2026, 12, 30).addDays(5), Date(2027, 1, 4));
    EXPECT_EQ(Date(2028, 2, 28).addDays(1), Date(2028, 2, 29));
}

TEST(DateTest, ComparesAndCountsDays) {
    Date early(2026, 11, 23);
    Date late(2026, 12, 1);

    EXPECT_TRUE(early < late);
    EXPECT_FALSE(late < early);
    EXPECT_EQ(early.daysUntil(late), 8);
    EXPECT_EQ(late.daysUntil(early), -8);
}

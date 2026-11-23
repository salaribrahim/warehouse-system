#pragma once
#include <string>

// A simple calendar date (year-month-day), used for stock batches.
// Invalid dates (e.g. 2026-02-30) are rejected with std::invalid_argument.
class Date {
public:
    Date(int year, int month, int day);

    // Reads a date written as "YYYY-MM-DD", e.g. "2026-11-23"
    static Date fromString(const std::string& text);
    // The current date on this computer
    static Date today();

    int year() const { return year_; }
    int month() const { return month_; }
    int day() const { return day_; }

    Date addDays(int days) const;
    int daysUntil(const Date& other) const;  // negative if other is in the past
    std::string toString() const;            // "YYYY-MM-DD"

    bool operator==(const Date& other) const;
    bool operator!=(const Date& other) const;
    bool operator<(const Date& other) const;
    bool operator<=(const Date& other) const;
    bool operator>(const Date& other) const;
    bool operator>=(const Date& other) const;

private:
    long long toDayNumber() const;
    static Date fromDayNumber(long long dayNumber);

    int year_;
    int month_;
    int day_;
};

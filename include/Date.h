/**
 * @file Date.h
 * @brief A simple calendar date.
 */
#pragma once
#include <string>

/**
 * @brief A calendar date (year, month, day), used for stock batches.
 *
 * Invalid dates such as 2026-02-30 are rejected. Internally a date can be
 * turned into a day number, which makes adding days and comparing simple.
 */
class Date {
public:
    /**
     * @brief Creates a date.
     * @throws std::invalid_argument if the date does not exist
     */
    Date(int year, int month, int day);

    /**
     * @brief Reads a date written as "YYYY-MM-DD", e.g. "2026-11-23".
     * @throws std::invalid_argument if the text has the wrong format or the date does not exist
     */
    static Date fromString(const std::string& text);

    /// @brief The current date on this computer.
    static Date today();

    int year() const { return year_; }    ///< Year, e.g. 2026
    int month() const { return month_; }  ///< Month, 1 to 12
    int day() const { return day_; }      ///< Day of the month, 1 to 31

    /// @brief Returns the date that is @p days later (or earlier if negative).
    Date addDays(int days) const;
    /// @brief Number of days from this date to @p other (negative if @p other is earlier).
    int daysUntil(const Date& other) const;
    /// @brief The date as text, "YYYY-MM-DD".
    std::string toString() const;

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

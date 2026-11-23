#include "Date.h"

#include <cctype>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int daysInMonth(int year, int month) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return days[month - 1];
}

}  // namespace

Date::Date(int year, int month, int day) : year_(year), month_(month), day_(day) {
    if (year < 1 || month < 1 || month > 12 || day < 1 || day > daysInMonth(year, month)) {
        throw std::invalid_argument("Invalid date");
    }
}

Date Date::fromString(const std::string& text) {
    // Expected format: YYYY-MM-DD (exactly 10 characters)
    bool ok = text.size() == 10 && text[4] == '-' && text[7] == '-';
    for (std::size_t i = 0; ok && i < text.size(); ++i) {
        if (i != 4 && i != 7 && !std::isdigit(static_cast<unsigned char>(text[i]))) {
            ok = false;
        }
    }
    if (!ok) {
        throw std::invalid_argument("Date must look like YYYY-MM-DD");
    }
    return Date(std::stoi(text.substr(0, 4)), std::stoi(text.substr(5, 2)),
                std::stoi(text.substr(8, 2)));
}

Date Date::today() {
    std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    return Date(local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
}

Date Date::addDays(int days) const {
    return fromDayNumber(toDayNumber() + days);
}

int Date::daysUntil(const Date& other) const {
    return static_cast<int>(other.toDayNumber() - toDayNumber());
}

std::string Date::toString() const {
    std::ostringstream out;
    out << std::setfill('0') << std::setw(4) << year_ << '-' << std::setw(2) << month_ << '-'
        << std::setw(2) << day_;
    return out.str();
}

bool Date::operator==(const Date& other) const { return toDayNumber() == other.toDayNumber(); }
bool Date::operator!=(const Date& other) const { return !(*this == other); }
bool Date::operator<(const Date& other) const { return toDayNumber() < other.toDayNumber(); }
bool Date::operator<=(const Date& other) const { return !(other < *this); }
bool Date::operator>(const Date& other) const { return other < *this; }
bool Date::operator>=(const Date& other) const { return !(*this < other); }

// Converts the date to "number of days since 1970-01-01" and back.
// This makes adding days and comparing dates simple.
// (Algorithm by Howard Hinnant, "chrono-compatible low-level date algorithms".)
long long Date::toDayNumber() const {
    const long long y = year_ - (month_ <= 2 ? 1 : 0);
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const long long yearOfEra = y - era * 400;
    const long long dayOfYear = (153 * (month_ + (month_ > 2 ? -3 : 9)) + 2) / 5 + day_ - 1;
    const long long dayOfEra = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear;
    return era * 146097 + dayOfEra - 719468;
}

Date Date::fromDayNumber(long long dayNumber) {
    dayNumber += 719468;
    const long long era = (dayNumber >= 0 ? dayNumber : dayNumber - 146096) / 146097;
    const long long dayOfEra = dayNumber - era * 146097;
    const long long yearOfEra =
        (dayOfEra - dayOfEra / 1460 + dayOfEra / 36524 - dayOfEra / 146096) / 365;
    const long long dayOfYear = dayOfEra - (365 * yearOfEra + yearOfEra / 4 - yearOfEra / 100);
    const long long mp = (5 * dayOfYear + 2) / 153;
    const int day = static_cast<int>(dayOfYear - (153 * mp + 2) / 5 + 1);
    const int month = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
    const int year = static_cast<int>(yearOfEra + era * 400 + (month <= 2 ? 1 : 0));
    return Date(year, month, day);
}

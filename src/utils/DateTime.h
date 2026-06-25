#pragma once

#include <chrono>
#include <string>
#include <sstream>
#include <iomanip>
#include <cstdio>

namespace weather::utils {

inline std::chrono::year_month_day parseDate(const std::string& date) {
    int y = 0, m = 0, d = 0;
    std::sscanf(date.c_str(), "%d-%d-%d", &y, &m, &d);
    return std::chrono::year_month_day{
        std::chrono::year{y},
        std::chrono::month{static_cast<unsigned>(m)},
        std::chrono::day{static_cast<unsigned>(d)}
    };
}

inline std::string formatDate(const std::chrono::year_month_day& ymd) {
    std::ostringstream oss;
    oss << std::setfill('0')
        << std::setw(4) << static_cast<int>(ymd.year()) << "-"
        << std::setw(2) << static_cast<unsigned>(ymd.month()) << "-"
        << std::setw(2) << static_cast<unsigned>(ymd.day());
    return oss.str();
}

inline std::string addDays(const std::string& date, int daysAhead) {
    using namespace std::chrono;
    sys_days base = sys_days{parseDate(date)};
    sys_days target = base + days{daysAhead};
    return formatDate(year_month_day{target});
}

inline long daysBetween(const std::string& fromDate, const std::string& toDate) {
    using namespace std::chrono;
    sys_days from = sys_days{parseDate(fromDate)};
    sys_days to = sys_days{parseDate(toDate)};
    return (to - from).count();
}

inline std::string nowAsIsoString() {
    auto now = std::chrono::system_clock::now();
    auto seconds = std::chrono::time_point_cast<std::chrono::seconds>(now);
    std::time_t t = std::chrono::system_clock::to_time_t(now);

    std::tm utcTm{};
#if defined(_WIN32)
    gmtime_s(&utcTm, &t);
#else
    gmtime_r(&t, &utcTm);
#endif

    std::ostringstream oss;
    oss << std::put_time(&utcTm, "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

}
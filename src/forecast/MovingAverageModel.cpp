#include "forecast/MovingAverageModel.h"

#include <chrono>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <cmath>
#include <numeric>

namespace weather::forecast {

namespace {

std::chrono::year_month_day parseDate(const std::string& date) {
    int y, m, d;
    std::sscanf(date.c_str(), "%d-%d-%d", &y, &m, &d);
    return std::chrono::year_month_day{
        std::chrono::year{y}, std::chrono::month{static_cast<unsigned>(m)},
        std::chrono::day{static_cast<unsigned>(d)}};
}

std::string formatDate(const std::chrono::year_month_day& ymd) {
    std::ostringstream oss;
    oss << std::setfill('0')
        << std::setw(4) << static_cast<int>(ymd.year()) << "-"
        << std::setw(2) << static_cast<unsigned>(ymd.month()) << "-"
        << std::setw(2) << static_cast<unsigned>(ymd.day());
    return oss.str();
}

}

MovingAverageModel::MovingAverageModel(int windowSize) : windowSize_(windowSize) {
    if (windowSize_ < 1) {
        throw std::invalid_argument("MovingAverageModel: windowSize must be >= 1");
    }
}

std::string MovingAverageModel::nextDate(const std::string& date, int daysAhead) const {
    using namespace std::chrono;
    sys_days base = sys_days{parseDate(date)};
    sys_days target = base + days{daysAhead};
    return formatDate(year_month_day{target});
}

std::vector<ForecastPoint> MovingAverageModel::forecast(
    const std::vector<TimeSeriesPoint>& history,
    int horizonDays) const
{
    std::vector<ForecastPoint> result;

    if (history.empty() || horizonDays <= 0) return result;

    int actualWindow = std::min(windowSize_, static_cast<int>(history.size()));

    double sum = 0.0;
    for (size_t i = history.size() - actualWindow; i < history.size(); ++i) {
        sum += history[i].value;
    }
    double avg = sum / actualWindow;

    double sumSq = 0.0;
    for (size_t i = history.size() - actualWindow; i < history.size(); ++i) {
        double diff = history[i].value - avg;
        sumSq += diff * diff;
    }
    double stddev = (actualWindow > 1) ? std::sqrt(sumSq / actualWindow) : 0.0;

    const std::string& lastDate = history.back().date;

    for (int day = 1; day <= horizonDays; ++day) {
        ForecastPoint point;
        point.targetDate = nextDate(lastDate, day);
        point.predictedValue = avg;
        point.predictedMin = avg - stddev;
        point.predictedMax = avg + stddev;
        result.push_back(std::move(point));
    }

    return result;
}

}
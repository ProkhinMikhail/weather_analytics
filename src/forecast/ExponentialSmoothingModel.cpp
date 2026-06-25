#include "forecast/ExponentialSmoothingModel.h"

#include <chrono>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <cmath>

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

ExponentialSmoothingModel::ExponentialSmoothingModel(double alpha) : alpha_(alpha) {
    if (alpha_ <= 0.0 || alpha_ > 1.0) {
        throw std::invalid_argument("ExponentialSmoothingModel: alpha must be in (0, 1]");
    }
}

std::string ExponentialSmoothingModel::nextDate(const std::string& date, int daysAhead) const {
    using namespace std::chrono;
    sys_days base = sys_days{parseDate(date)};
    sys_days target = base + days{daysAhead};
    return formatDate(year_month_day{target});
}

double ExponentialSmoothingModel::computeSmoothedValue(
    const std::vector<TimeSeriesPoint>& history) const
{
    // S_t = alpha * y_t + (1 - alpha) * S_{t-1}
    double smoothed = history.front().value;
    for (size_t i = 1; i < history.size(); ++i) {
        smoothed = alpha_ * history[i].value + (1.0 - alpha_) * smoothed;
    }
    return smoothed;
}

std::vector<ForecastPoint> ExponentialSmoothingModel::forecast(
    const std::vector<TimeSeriesPoint>& history,
    int horizonDays) const
{
    std::vector<ForecastPoint> result;
    if (history.empty() || horizonDays <= 0) return result;

    double smoothedValue = computeSmoothedValue(history);

    double sumSqError = 0.0;
    int errorCount = 0;
    {
        double runningSmoothed = history.front().value;
        for (size_t i = 1; i < history.size(); ++i) {
            double predicted = runningSmoothed;
            double actual = history[i].value;
            double error = actual - predicted;
            sumSqError += error * error;
            ++errorCount;
            runningSmoothed = alpha_ * actual + (1.0 - alpha_) * runningSmoothed;
        }
    }
    double rmse = (errorCount > 0) ? std::sqrt(sumSqError / errorCount) : 0.0;

    const std::string& lastDate = history.back().date;

    for (int day = 1; day <= horizonDays; ++day) {
        ForecastPoint point;
        point.targetDate = nextDate(lastDate, day);
        point.predictedValue = smoothedValue;
        point.predictedMin = smoothedValue - rmse;
        point.predictedMax = smoothedValue + rmse;
        result.push_back(std::move(point));
    }

    return result;
}

}
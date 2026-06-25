#include "forecast/LinearRegressionModel.h"

#include <chrono>
#include <sstream>
#include <iomanip>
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

std::string LinearRegressionModel::nextDate(const std::string& date, int daysAhead) const {
    using namespace std::chrono;
    sys_days base = sys_days{parseDate(date)};
    sys_days target = base + days{daysAhead};
    return formatDate(year_month_day{target});
}

std::vector<ForecastPoint> LinearRegressionModel::forecast(
    const std::vector<TimeSeriesPoint>& history,
    int horizonDays) const
{
    std::vector<ForecastPoint> result;
    if (history.size() < 2 || horizonDays <= 0) return result;

    size_t n = history.size();
    double sumX = 0, sumY = 0, sumXY = 0, sumX2 = 0;

    for (size_t i = 0; i < n; ++i) {
        double x = static_cast<double>(i);
        double y = history[i].value;
        sumX += x;
        sumY += y;
        sumXY += x * y;
        sumX2 += x * x;
    }

    double nD = static_cast<double>(n);
    double denominator = nD * sumX2 - sumX * sumX;

    double slope = 0.0;
    double intercept = sumY / nD;

    if (denominator != 0.0) {
        slope = (nD * sumXY - sumX * sumY) / denominator;
        intercept = (sumY - slope * sumX) / nD;
    }

    double sumSqResidual = 0.0;
    for (size_t i = 0; i < n; ++i) {
        double predicted = slope * static_cast<double>(i) + intercept;
        double residual = history[i].value - predicted;
        sumSqResidual += residual * residual;
    }
    double rmse = std::sqrt(sumSqResidual / nD);

    const std::string& lastDate = history.back().date;

    for (int day = 1; day <= horizonDays; ++day) {
        double futureX = static_cast<double>(n - 1 + day);
        double predicted = slope * futureX + intercept;

        ForecastPoint point;
        point.targetDate = nextDate(lastDate, day);
        point.predictedValue = predicted;

        double horizonFactor = 1.0 + 0.1 * day;
        point.predictedMin = predicted - rmse * horizonFactor;
        point.predictedMax = predicted + rmse * horizonFactor;
        result.push_back(std::move(point));
    }

    return result;
}

}
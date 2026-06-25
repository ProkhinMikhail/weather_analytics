#include "analytics/TrendAnalyzer.h"
#include "analytics/StatsUtils.h"

#include <array>
#include <stdexcept>

namespace weather::analytics {

namespace {

int extractMonth(const std::string& observedAt) {
    if (observedAt.size() < 7) throw std::runtime_error("Unexpected observed_at format");
    return std::stoi(observedAt.substr(5, 2));
}

}

TrendAnalyzer::TrendAnalyzer(db::Repository& repo) : repo_(repo) {}

std::vector<MonthlyAverage> TrendAnalyzer::monthlyTemperatureAverages(int stationId, int year) {
    std::string fromDate = std::to_string(year) + "-01-01";
    std::string toDate = std::to_string(year + 1) + "-01-01";

    auto observations = repo_.getObservations(stationId, fromDate, toDate);

    std::array<std::vector<db::WeatherObservation>, 12> byMonth;
    for (auto& obs : observations) {
        int month = extractMonth(obs.observedAt);
        byMonth[month - 1].push_back(obs);
    }

    std::vector<MonthlyAverage> result;
    result.reserve(12);
    for (int m = 0; m < 12; ++m) {
        MonthlyAverage avg;
        avg.month = m + 1;
        avg.sampleCount = static_cast<int>(byMonth[m].size());
        avg.avgTemp = stats::average(byMonth[m], [](const auto& o) { return o.temperatureC; });
        avg.totalPrecipMm = stats::sumValue(byMonth[m], [](const auto& o) { return o.precipitationMm; });
        result.push_back(avg);
    }
    return result;
}

std::vector<YearlyAverage> TrendAnalyzer::yearlyAverages(int stationId, int fromYear, int toYear) {
    std::vector<YearlyAverage> results;

    for (int year = fromYear; year <= toYear; ++year) {
        std::string fromDate = std::to_string(year) + "-01-01";
        std::string toDate = std::to_string(year + 1) + "-01-01";

        auto observations = repo_.getObservations(stationId, fromDate, toDate);

        YearlyAverage avg;
        avg.year = year;
        avg.sampleCount = static_cast<int>(observations.size());
        avg.avgTemp = stats::average(observations, [](const auto& o) { return o.temperatureC; });
        avg.totalPrecipMm = stats::sumValue(observations, [](const auto& o) { return o.precipitationMm; });

        results.push_back(avg);
    }

    return results;
}

ClimateTrend TrendAnalyzer::longTermTemperatureTrend(int stationId, int fromYear, int toYear) {
    auto yearly = yearlyAverages(stationId, fromYear, toYear);

    std::vector<double> xs;
    std::vector<double> ys;

    for (const auto& y : yearly) {
        if (y.avgTemp.has_value()) {
            xs.push_back(static_cast<double>(y.year));
            ys.push_back(*y.avgTemp);
        }
    }

    ClimateTrend trend;
    trend.metric = "temperature";
    trend.yearsUsed = static_cast<int>(xs.size());

    if (xs.size() < 2) {
        return trend;
    }

    // МНК: slope = (n*Σxy - Σx*Σy) / (n*Σx² - (Σx)²)
    double n = static_cast<double>(xs.size());
    double sumX = 0, sumY = 0, sumXY = 0, sumX2 = 0, sumY2 = 0;

    for (size_t i = 0; i < xs.size(); ++i) {
        sumX += xs[i];
        sumY += ys[i];
        sumXY += xs[i] * ys[i];
        sumX2 += xs[i] * xs[i];
        sumY2 += ys[i] * ys[i];
    }

    double denominator = n * sumX2 - sumX * sumX;
    if (denominator == 0.0) {
        return trend;
    }

    trend.slopePerYear = (n * sumXY - sumX * sumY) / denominator;
    trend.intercept = (sumY - trend.slopePerYear * sumX) / n;

    double meanY = sumY / n;
    double ssTotal = 0, ssResidual = 0;
    for (size_t i = 0; i < xs.size(); ++i) {
        double predicted = trend.slopePerYear * xs[i] + trend.intercept;
        ssResidual += (ys[i] - predicted) * (ys[i] - predicted);
        ssTotal += (ys[i] - meanY) * (ys[i] - meanY);
    }
    trend.rSquared = (ssTotal > 0.0) ? (1.0 - ssResidual / ssTotal) : 0.0;

    return trend;
}

}
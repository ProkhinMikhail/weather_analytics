#pragma once

#include "db/Repository.h"

#include <string>
#include <vector>
#include <optional>

namespace weather::analytics {

struct MonthlyAverage {
    int month = 0;
    std::optional<double> avgTemp;
    std::optional<double> totalPrecipMm;
    int sampleCount = 0;
};

struct YearlyAverage {
    int year = 0;
    std::optional<double> avgTemp;
    std::optional<double> totalPrecipMm;
    int sampleCount = 0;
};

struct ClimateTrend {
    std::string metric;
    double slopePerYear = 0.0;
    double intercept = 0.0;
    double rSquared = 0.0;
    int yearsUsed = 0;
};

class TrendAnalyzer {
public:
    explicit TrendAnalyzer(db::Repository& repo);

    std::vector<MonthlyAverage> monthlyTemperatureAverages(int stationId, int year);

    std::vector<YearlyAverage> yearlyAverages(int stationId, int fromYear, int toYear);

    ClimateTrend longTermTemperatureTrend(int stationId, int fromYear, int toYear);

private:
    db::Repository& repo_;
};

}
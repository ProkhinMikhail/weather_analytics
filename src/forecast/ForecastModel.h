#pragma once

#include <string>
#include <vector>
#include <optional>

namespace weather::forecast {

struct TimeSeriesPoint {
    std::string date;
    double value = 0.0;
};

struct ForecastPoint {
    std::string targetDate;
    double predictedValue = 0.0;
    std::optional<double> predictedMin;
    std::optional<double> predictedMax;
};

class ForecastModel {
public:
    virtual ~ForecastModel() = default;

    virtual std::vector<ForecastPoint> forecast(
        const std::vector<TimeSeriesPoint>& history,
        int horizonDays) const = 0;

    virtual std::string modelName() const = 0;
};

}
#pragma once

#include "forecast/ForecastModel.h"

namespace weather::forecast {

class ExponentialSmoothingModel : public ForecastModel {
public:
    explicit ExponentialSmoothingModel(double alpha = 0.3);

    std::vector<ForecastPoint> forecast(
        const std::vector<TimeSeriesPoint>& history,
        int horizonDays) const override;

    std::string modelName() const override { return "exponential_smoothing"; }

private:
    double alpha_;

    std::string nextDate(const std::string& date, int daysAhead) const;

    double computeSmoothedValue(const std::vector<TimeSeriesPoint>& history) const;
};

}
#pragma once

#include "forecast/ForecastModel.h"

namespace weather::forecast {

class LinearRegressionModel : public ForecastModel {
public:
    LinearRegressionModel() = default;

    std::vector<ForecastPoint> forecast(
        const std::vector<TimeSeriesPoint>& history,
        int horizonDays) const override;

    std::string modelName() const override { return "linear_regression"; }

private:
    std::string nextDate(const std::string& date, int daysAhead) const;
};

}
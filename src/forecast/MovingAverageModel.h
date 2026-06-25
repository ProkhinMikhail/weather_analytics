#pragma once

#include "forecast/ForecastModel.h"

namespace weather::forecast {

class MovingAverageModel : public ForecastModel {
public:
    explicit MovingAverageModel(int windowSize = 7);

    std::vector<ForecastPoint> forecast(
        const std::vector<TimeSeriesPoint>& history,
        int horizonDays) const override;

    std::string modelName() const override { return "moving_average"; }

private:
    int windowSize_;

    std::string nextDate(const std::string& date, int daysAhead) const;
};

}
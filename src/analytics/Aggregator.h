#pragma once

#include "db/Repository.h"

#include <string>
#include <vector>
#include <optional>

namespace weather::analytics {

enum class PeriodType { Day, Month, Year };

std::string periodTypeToString(PeriodType type);

struct AggregateResult {
    int stationId = 0;
    PeriodType periodType = PeriodType::Day;
    std::string periodStart;
    std::optional<double> avgTemp;
    std::optional<double> minTemp;
    std::optional<double> maxTemp;
    std::optional<double> totalPrecipMm;
    std::optional<double> avgHumidityPct;
    std::optional<double> avgPressureHpa;
    std::optional<double> avgWindSpeedMs;
};

class Aggregator {
public:
    explicit Aggregator(db::Repository& repo);
    std::vector<AggregateResult> computeAggregates(
        int stationId,
        const std::string& fromDate,
        const std::string& toDate,
        PeriodType periodType);

    void persistAggregates(const std::vector<AggregateResult>& aggregates);

private:
    db::Repository& repo_;
};

}
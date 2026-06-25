#include "analytics/Aggregator.h"
#include "analytics/StatsUtils.h"

#include <map>
#include <stdexcept>

namespace weather::analytics {

namespace {

std::string periodKey(const std::string& observedAt, PeriodType type) {
    if (observedAt.size() < 10) {
        throw std::runtime_error("Unexpected observed_at format: " + observedAt);
    }
    switch (type) {
        case PeriodType::Day:
            return observedAt.substr(0, 10);
        case PeriodType::Month:
            return observedAt.substr(0, 7) + "-01";
        case PeriodType::Year:
            return observedAt.substr(0, 4) + "-01-01";
    }
    return observedAt.substr(0, 10);
}

}

std::string periodTypeToString(PeriodType type) {
    switch (type) {
        case PeriodType::Day:   return "day";
        case PeriodType::Month: return "month";
        case PeriodType::Year:  return "year";
    }
    return "day";
}

Aggregator::Aggregator(db::Repository& repo) : repo_(repo) {}

std::vector<AggregateResult> Aggregator::computeAggregates(
    int stationId,
    const std::string& fromDate,
    const std::string& toDate,
    PeriodType periodType)
{
    auto observations = repo_.getObservations(stationId, fromDate, toDate);

    std::map<std::string, std::vector<db::WeatherObservation>> groups;
    for (auto& obs : observations) {
        std::string key = periodKey(obs.observedAt, periodType);
        groups[key].push_back(obs);
    }

    std::vector<AggregateResult> results;
    results.reserve(groups.size());

    for (const auto& [periodStart, groupObs] : groups) {
        AggregateResult result;
        result.stationId = stationId;
        result.periodType = periodType;
        result.periodStart = periodStart;

        result.avgTemp = stats::average(groupObs, [](const auto& o) { return o.temperatureC; });
        result.minTemp = stats::minValue(groupObs, [](const auto& o) { return o.temperatureC; });
        result.maxTemp = stats::maxValue(groupObs, [](const auto& o) { return o.temperatureC; });
        result.totalPrecipMm = stats::sumValue(groupObs, [](const auto& o) { return o.precipitationMm; });
        result.avgHumidityPct = stats::average(groupObs, [](const auto& o) { return o.humidityPct; });
        result.avgPressureHpa = stats::average(groupObs, [](const auto& o) { return o.pressureHpa; });
        result.avgWindSpeedMs = stats::average(groupObs, [](const auto& o) { return o.windSpeedMs; });

        results.push_back(std::move(result));
    }

    return results;
}

void Aggregator::persistAggregates(const std::vector<AggregateResult>& aggregates) {
    for (const auto& agg : aggregates) {
        db::WeatherAggregate dto;
        dto.stationId = agg.stationId;
        dto.periodType = periodTypeToString(agg.periodType);
        dto.periodStart = agg.periodStart;
        dto.avgTemp = agg.avgTemp;
        dto.minTemp = agg.minTemp;
        dto.maxTemp = agg.maxTemp;
        dto.totalPrecipMm = agg.totalPrecipMm;
        dto.avgHumidityPct = agg.avgHumidityPct;
        dto.avgPressureHpa = agg.avgPressureHpa;
        dto.avgWindSpeedMs = agg.avgWindSpeedMs;
        repo_.upsertAggregate(dto);
    }
}

}
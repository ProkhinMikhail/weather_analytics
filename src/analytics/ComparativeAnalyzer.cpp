#include "analytics/ComparativeAnalyzer.h"
#include "analytics/StatsUtils.h"

namespace weather::analytics {

ComparativeAnalyzer::ComparativeAnalyzer(db::Repository& repo) : repo_(repo) {}

std::vector<StationSummary> ComparativeAnalyzer::compareStations(
    const std::vector<int>& stationIds,
    const std::string& fromDate,
    const std::string& toDate)
{
    std::vector<StationSummary> summaries;
    summaries.reserve(stationIds.size());

    auto stations = repo_.listStations();

    for (int stationId : stationIds) {
        auto observations = repo_.getObservations(stationId, fromDate, toDate);

        StationSummary summary;
        summary.stationId = stationId;
        summary.sampleCount = static_cast<int>(observations.size());

        for (const auto& station : stations) {
            if (station.id == stationId) {
                summary.city = station.city;
                break;
            }
        }

        summary.avgTemp = stats::average(observations, [](const auto& o) { return o.temperatureC; });
        summary.minTemp = stats::minValue(observations, [](const auto& o) { return o.temperatureC; });
        summary.maxTemp = stats::maxValue(observations, [](const auto& o) { return o.temperatureC; });
        summary.totalPrecipMm = stats::sumValue(observations, [](const auto& o) { return o.precipitationMm; });
        summary.avgHumidityPct = stats::average(observations, [](const auto& o) { return o.humidityPct; });
        summary.avgWindSpeedMs = stats::average(observations, [](const auto& o) { return o.windSpeedMs; });
        summary.avgPressureHpa = stats::average(observations, [](const auto& o) { return o.pressureHpa; });

        summaries.push_back(std::move(summary));
    }

    return summaries;
}

std::optional<StationSummary> ComparativeAnalyzer::warmest(
    const std::vector<StationSummary>& summaries)
{
    std::optional<StationSummary> result;
    for (const auto& s : summaries) {
        if (!s.avgTemp.has_value()) continue;
        if (!result.has_value() || *s.avgTemp > *result->avgTemp) result = s;
    }
    return result;
}

std::optional<StationSummary> ComparativeAnalyzer::coldest(
    const std::vector<StationSummary>& summaries)
{
    std::optional<StationSummary> result;
    for (const auto& s : summaries) {
        if (!s.avgTemp.has_value()) continue;
        if (!result.has_value() || *s.avgTemp < *result->avgTemp) result = s;
    }
    return result;
}

std::optional<StationSummary> ComparativeAnalyzer::wettest(
    const std::vector<StationSummary>& summaries)
{
    std::optional<StationSummary> result;
    for (const auto& s : summaries) {
        if (!s.totalPrecipMm.has_value()) continue;
        if (!result.has_value() || *s.totalPrecipMm > *result->totalPrecipMm) result = s;
    }
    return result;
}

std::optional<StationSummary> ComparativeAnalyzer::driest(
    const std::vector<StationSummary>& summaries)
{
    std::optional<StationSummary> result;
    for (const auto& s : summaries) {
        if (!s.totalPrecipMm.has_value()) continue;
        if (!result.has_value() || *s.totalPrecipMm < *result->totalPrecipMm) result = s;
    }
    return result;
}

std::optional<StationSummary> ComparativeAnalyzer::windiest(
    const std::vector<StationSummary>& summaries)
{
    std::optional<StationSummary> result;
    for (const auto& s : summaries) {
        if (!s.avgWindSpeedMs.has_value()) continue;
        if (!result.has_value() || *s.avgWindSpeedMs > *result->avgWindSpeedMs) result = s;
    }
    return result;
}

std::optional<StationSummary> ComparativeAnalyzer::mostHumid(
    const std::vector<StationSummary>& summaries)
{
    std::optional<StationSummary> result;
    for (const auto& s : summaries) {
        if (!s.avgHumidityPct.has_value()) continue;
        if (!result.has_value() || *s.avgHumidityPct > *result->avgHumidityPct) result = s;
    }
    return result;
}

}
#pragma once

#include "db/Repository.h"

#include <string>
#include <vector>
#include <optional>

namespace weather::analytics {

struct StationSummary {
    int stationId = 0;
    std::string city;
    std::optional<double> avgTemp;
    std::optional<double> minTemp;
    std::optional<double> maxTemp;
    std::optional<double> totalPrecipMm;
    std::optional<double> avgHumidityPct;
    std::optional<double> avgWindSpeedMs;   // добавлено
    std::optional<double> avgPressureHpa;   // добавлено
    int sampleCount = 0;
};

class ComparativeAnalyzer {
public:
    explicit ComparativeAnalyzer(db::Repository& repo);

    std::vector<StationSummary> compareStations(
        const std::vector<int>& stationIds,
        const std::string& fromDate,
        const std::string& toDate);

    std::optional<StationSummary> warmest(const std::vector<StationSummary>& summaries);
    std::optional<StationSummary> coldest(const std::vector<StationSummary>& summaries);
    std::optional<StationSummary> wettest(const std::vector<StationSummary>& summaries);

    std::optional<StationSummary> driest(const std::vector<StationSummary>& summaries);
    std::optional<StationSummary> windiest(const std::vector<StationSummary>& summaries);
    std::optional<StationSummary> mostHumid(const std::vector<StationSummary>& summaries);

private:
    db::Repository& repo_;
};

}
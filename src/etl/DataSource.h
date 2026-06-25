#pragma once

#include <string>
#include <vector>
#include <optional>

namespace weather::etl {

struct RawObservation {
    std::string observedAtRaw;
    std::optional<double> temperatureC;
    std::optional<double> humidityPct;
    std::optional<double> pressureHpa;
    std::optional<double> windSpeedRaw;
    std::optional<double> precipitationMm;
    std::optional<double> cloudCoverPct;
    std::string windSpeedUnit;
};

class DataSource {
public:
    virtual ~DataSource() = default;
    virtual std::vector<RawObservation> fetchHistorical(
        double latitude,
        double longitude,
        const std::string& fromDate,
        const std::string& toDate) = 0;

    virtual std::string sourceName() const = 0;
};

}
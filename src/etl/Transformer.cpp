#include "etl/Transformer.h"

namespace weather::etl {

std::optional<double> Transformer::normalizeWindSpeed(
    std::optional<double> value, const std::string& unit) const
{
    if (!value.has_value()) return std::nullopt;

    if (unit == "ms" || unit.empty()) {
        return value;
    }
    if (unit == "kmh") {
        return *value / 3.6; // км/ч -> м/с
    }
    if (unit == "mph") {
        return *value * 0.44704; // мили/ч -> м/с
    }
    if (unit == "kn") {
        return *value * 0.514444; // узлы -> м/с
    }

    return value;
}

std::string Transformer::normalizeTimestamp(const std::string& raw) const {
    std::string result = raw;

    bool hasSeconds = (result.size() >= 19);
    bool hasZone = !result.empty() &&
        (result.back() == 'Z' || result.find('+', 10) != std::string::npos);

    if (!hasSeconds) {
        result += ":00";
    }
    if (!hasZone) {
        result += "Z";
    }

    return result;
}

std::vector<db::WeatherObservation> Transformer::transform(
    const std::vector<RawObservation>& observations,
    int stationId,
    const std::string& source) const
{
    std::vector<db::WeatherObservation> result;
    result.reserve(observations.size());

    for (const auto& raw : observations) {
        db::WeatherObservation obs;
        obs.stationId = stationId;
        obs.source = source;
        obs.observedAt = normalizeTimestamp(raw.observedAtRaw);

        obs.temperatureC = raw.temperatureC;
        obs.humidityPct = raw.humidityPct;
        obs.pressureHpa = raw.pressureHpa;
        obs.windSpeedMs = normalizeWindSpeed(raw.windSpeedRaw, raw.windSpeedUnit);
        obs.precipitationMm = raw.precipitationMm;
        obs.cloudCoverPct = raw.cloudCoverPct;

        result.push_back(std::move(obs));
    }

    return result;
}

}
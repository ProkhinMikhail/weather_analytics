#include "etl/Validator.h"

namespace weather::etl {

Validator::Validator(ValidationRanges ranges) : ranges_(ranges) {}

std::optional<double> Validator::checkRange(
    std::optional<double> value,
    double min, double max,
    const std::string& fieldName,
    const std::string& observedAtRaw,
    std::vector<ValidationIssue>& issues) const
{
    if (!value.has_value()) return std::nullopt;

    if (*value < min || *value > max) {
        issues.push_back({observedAtRaw, fieldName + "_out_of_range"});
        return std::nullopt;
    }

    return value;
}

ValidationResult Validator::validate(const std::vector<RawObservation>& observations) const {
    ValidationResult result;
    result.valid.reserve(observations.size());

    for (const auto& obs : observations) {
        if (obs.observedAtRaw.empty()) {
            result.rejected.push_back({obs.observedAtRaw, "missing_timestamp"});
            continue;
        }

        RawObservation cleaned = obs;

        cleaned.temperatureC = checkRange(
            obs.temperatureC, ranges_.minTempC, ranges_.maxTempC,
            "temperature", obs.observedAtRaw, result.rejected);

        cleaned.humidityPct = checkRange(
            obs.humidityPct, ranges_.minHumidityPct, ranges_.maxHumidityPct,
            "humidity", obs.observedAtRaw, result.rejected);

        cleaned.pressureHpa = checkRange(
            obs.pressureHpa, ranges_.minPressureHpa, ranges_.maxPressureHpa,
            "pressure", obs.observedAtRaw, result.rejected);

        cleaned.windSpeedRaw = checkRange(
            obs.windSpeedRaw, ranges_.minWindSpeedMs, ranges_.maxWindSpeedMs,
            "wind_speed", obs.observedAtRaw, result.rejected);

        cleaned.precipitationMm = checkRange(
            obs.precipitationMm, ranges_.minPrecipitationMm, ranges_.maxPrecipitationMm,
            "precipitation", obs.observedAtRaw, result.rejected);

        cleaned.cloudCoverPct = checkRange(
            obs.cloudCoverPct, ranges_.minCloudCoverPct, ranges_.maxCloudCoverPct,
            "cloud_cover", obs.observedAtRaw, result.rejected);

        result.valid.push_back(std::move(cleaned));
    }

    return result;
}

}
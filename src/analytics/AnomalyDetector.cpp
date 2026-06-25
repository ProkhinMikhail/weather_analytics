#include "analytics/AnomalyDetector.h"
#include "analytics/StatsUtils.h"

namespace weather::analytics {

AnomalyDetector::AnomalyDetector(db::Repository& repo, AnomalyDetectionConfig config)
    : repo_(repo), config_(config) {}

std::vector<db::Anomaly> AnomalyDetector::detectByZScore(
    int stationId,
    const std::vector<db::WeatherObservation>& observations,
    const std::string& metricName,
    std::optional<double> (*getter)(const db::WeatherObservation&))
{
    std::vector<db::Anomaly> anomalies;

    auto mean = stats::average(observations, getter);
    if (!mean.has_value()) return anomalies;

    auto stddev = stats::standardDeviation(observations, getter, *mean);
    if (!stddev.has_value() || *stddev == 0.0) return anomalies;

    for (const auto& obs : observations) {
        auto value = getter(obs);
        if (!value.has_value()) continue;

        double zScore = (*value - *mean) / *stddev;
        if (std::abs(zScore) < config_.zScoreThreshold) continue;

        db::Anomaly anomaly;
        anomaly.stationId = stationId;
        anomaly.observedAt = obs.observedAt;
        anomaly.metric = metricName;
        anomaly.value = *value;
        anomaly.expectedValue = mean;
        anomaly.deviation = zScore;
        anomaly.anomalyType = (zScore > 0) ? "spike_high" : "spike_low";
        anomaly.detectionMethod = "zscore";

        anomalies.push_back(std::move(anomaly));
    }

    return anomalies;
}

std::vector<db::Anomaly> AnomalyDetector::detectTemperatureAnomalies(
    int stationId, const std::string& fromDate, const std::string& toDate)
{
    auto observations = repo_.getObservations(stationId, fromDate, toDate);
    return detectByZScore(
        stationId, observations, "temperature",
        [](const db::WeatherObservation& o) { return o.temperatureC; });
}

std::vector<db::Anomaly> AnomalyDetector::detectWindAnomalies(
    int stationId, const std::string& fromDate, const std::string& toDate)
{
    auto observations = repo_.getObservations(stationId, fromDate, toDate);
    return detectByZScore(
        stationId, observations, "wind_speed",
        [](const db::WeatherObservation& o) { return o.windSpeedMs; });
}

std::vector<db::Anomaly> AnomalyDetector::detectPrecipitationAnomalies(
    int stationId, const std::string& fromDate, const std::string& toDate)
{
    auto observations = repo_.getObservations(stationId, fromDate, toDate);
    std::vector<db::Anomaly> anomalies;

    // Разовые аномально сильные осадки
    for (const auto& obs : observations) {
        if (!obs.precipitationMm.has_value()) continue;
        if (*obs.precipitationMm < config_.heavyPrecipitationThresholdMm) continue;

        db::Anomaly anomaly;
        anomaly.stationId = stationId;
        anomaly.observedAt = obs.observedAt;
        anomaly.metric = "precipitation";
        anomaly.value = *obs.precipitationMm;
        anomaly.expectedValue = config_.heavyPrecipitationThresholdMm;
        anomaly.anomalyType = "heavy_precipitation";
        anomaly.detectionMethod = "threshold";

        anomalies.push_back(std::move(anomaly));
    }

    // Длительные периоды без осадков
    int consecutiveDryCount = 0;
    std::string drySpellStart;

    for (const auto& obs : observations) {
        bool isDry = !obs.precipitationMm.has_value() || *obs.precipitationMm == 0.0;

        if (isDry) {
            if (consecutiveDryCount == 0) drySpellStart = obs.observedAt;
            ++consecutiveDryCount;
        } else {
            if (consecutiveDryCount >= config_.drySpellMinDays) {
                db::Anomaly anomaly;
                anomaly.stationId = stationId;
                anomaly.observedAt = drySpellStart;
                anomaly.metric = "precipitation";
                anomaly.value = 0.0;
                anomaly.deviation = consecutiveDryCount;
                anomaly.anomalyType = "dry_spell";
                anomaly.detectionMethod = "consecutive_days_threshold";

                anomalies.push_back(std::move(anomaly));
            }
            consecutiveDryCount = 0;
        }
    }

    if (consecutiveDryCount >= config_.drySpellMinDays) {
        db::Anomaly anomaly;
        anomaly.stationId = stationId;
        anomaly.observedAt = drySpellStart;
        anomaly.metric = "precipitation";
        anomaly.value = 0.0;
        anomaly.deviation = consecutiveDryCount;
        anomaly.anomalyType = "dry_spell";
        anomaly.detectionMethod = "consecutive_days_threshold";

        anomalies.push_back(std::move(anomaly));
    }

    return anomalies;
}

void AnomalyDetector::persistAnomalies(const std::vector<db::Anomaly>& anomalies) {
    for (const auto& anomaly : anomalies) {
        repo_.insertAnomaly(anomaly);
    }
}

}
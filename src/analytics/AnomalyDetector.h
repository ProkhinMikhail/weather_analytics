#pragma once

#include "db/Repository.h"

#include <string>
#include <vector>

namespace weather::analytics {

struct AnomalyDetectionConfig {
    double zScoreThreshold = 2.5;
    double heavyPrecipitationThresholdMm = 30.0;
    int drySpellMinDays = 14;
};

class AnomalyDetector {
public:
    explicit AnomalyDetector(db::Repository& repo, AnomalyDetectionConfig config = {});

    std::vector<db::Anomaly> detectTemperatureAnomalies(
        int stationId, const std::string& fromDate, const std::string& toDate);

    std::vector<db::Anomaly> detectWindAnomalies(
        int stationId, const std::string& fromDate, const std::string& toDate);

    std::vector<db::Anomaly> detectPrecipitationAnomalies(
        int stationId, const std::string& fromDate, const std::string& toDate);

    void persistAnomalies(const std::vector<db::Anomaly>& anomalies);

private:
    db::Repository& repo_;
    AnomalyDetectionConfig config_;

    std::vector<db::Anomaly> detectByZScore(
        int stationId,
        const std::vector<db::WeatherObservation>& observations,
        const std::string& metricName,
        std::optional<double> (*getter)(const db::WeatherObservation&));
};

}
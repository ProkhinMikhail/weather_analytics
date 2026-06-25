#pragma once

#include "db/Database.h"

#include <string>
#include <vector>
#include <optional>
#include <chrono>

namespace weather::db {

// ---------- DTO ----------

struct Station {
    int id = 0;
    std::string name;
    std::string city;
    std::string country;
    double latitude = 0.0;
    double longitude = 0.0;
    std::string source;
};

struct WeatherObservation {
    long long id = 0;
    int stationId = 0;
    std::string observedAt;          // ISO 8601, напр. "2024-01-15T12:00:00Z"
    std::optional<double> temperatureC;
    std::optional<double> humidityPct;
    std::optional<double> pressureHpa;
    std::optional<double> windSpeedMs;
    std::optional<double> precipitationMm;
    std::optional<double> cloudCoverPct;
    std::string source;
};

struct WeatherAggregate {
    long long id = 0;
    int stationId = 0;
    std::string periodType;
    std::string periodStart;
    std::optional<double> avgTemp;
    std::optional<double> minTemp;
    std::optional<double> maxTemp;
    std::optional<double> totalPrecipMm;
    std::optional<double> avgHumidityPct;
    std::optional<double> avgPressureHpa;
    std::optional<double> avgWindSpeedMs;
};

struct Anomaly {
    long long id = 0;
    int stationId = 0;
    std::string observedAt;
    std::string metric;
    double value = 0.0;
    std::optional<double> expectedValue;
    std::optional<double> deviation;
    std::string anomalyType;
    std::string detectionMethod;
};

struct Forecast {
    long long id = 0;
    int stationId = 0;
    std::string targetDate;
    std::string metric;
    double predictedValue = 0.0;
    std::optional<double> predictedValueMin;
    std::optional<double> predictedValueMax;
    std::string modelName;
};


class Repository {
public:
    explicit Repository(Database& db);

    Station upsertStation(const Station& station);
    std::optional<Station> findStationByCity(const std::string& city, const std::string& source);
    std::vector<Station> listStations();

    bool insertObservation(const WeatherObservation& obs);

    int insertObservationsBatch(const std::vector<WeatherObservation>& observations);

    std::vector<WeatherObservation> getObservations(
        int stationId,
        const std::string& fromDate,
        const std::string& toDate);

    void upsertAggregate(const WeatherAggregate& aggregate);

    void insertAnomaly(const Anomaly& anomaly);
    std::vector<Anomaly> getAnomalies(
        int stationId,
        const std::string& fromDate,
        const std::string& toDate);

    void upsertForecast(const Forecast& forecast);
    std::vector<Forecast> getForecasts(int stationId, const std::string& metric);

    void logEtlEvent(
        const std::string& runId,
        const std::string& source,
        std::optional<int> stationId,
        const std::string& status,
        const std::string& message,
        int rowsLoaded = 0);

private:
    Database& db_;
};

}
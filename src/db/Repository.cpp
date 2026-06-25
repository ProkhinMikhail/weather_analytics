#include "db/Repository.h"

#include <pqxx/pqxx>
#include <sstream>

namespace weather::db {

Repository::Repository(Database& db) : db_(db) {}

Station Repository::upsertStation(const Station& station) {
    pqxx::work txn(db_.connection());

    auto result = txn.exec(
        "INSERT INTO stations (name, city, country, latitude, longitude, source) "
        "VALUES ($1, $2, $3, $4, $5, $6) "
        "ON CONFLICT (city, source) DO UPDATE SET "
        "  name = EXCLUDED.name, "
        "  country = EXCLUDED.country, "
        "  latitude = EXCLUDED.latitude, "
        "  longitude = EXCLUDED.longitude "
        "RETURNING id, name, city, country, latitude, longitude, source",
        pqxx::params{station.name, station.city, station.country,
                      station.latitude, station.longitude, station.source}
    );
    txn.commit();

    const auto& row = result[0];
    Station saved;
    saved.id = row["id"].as<int>();
    saved.name = row["name"].as<std::string>();
    saved.city = row["city"].as<std::string>();
    saved.country = row["country"].as<std::string>();
    saved.latitude = row["latitude"].as<double>();
    saved.longitude = row["longitude"].as<double>();
    saved.source = row["source"].as<std::string>();
    return saved;
}

std::optional<Station> Repository::findStationByCity(
    const std::string& city, const std::string& source)
{
    pqxx::work txn(db_.connection());
    auto result = txn.exec(
        "SELECT id, name, city, country, latitude, longitude, source "
        "FROM stations WHERE city = $1 AND source = $2",
        pqxx::params{city, source}
    );
    txn.commit();

    if (result.empty()) return std::nullopt;

    const auto& row = result[0];
    Station s;
    s.id = row["id"].as<int>();
    s.name = row["name"].as<std::string>();
    s.city = row["city"].as<std::string>();
    s.country = row["country"].as<std::string>();
    s.latitude = row["latitude"].as<double>();
    s.longitude = row["longitude"].as<double>();
    s.source = row["source"].as<std::string>();
    return s;
}

std::vector<Station> Repository::listStations() {
    pqxx::work txn(db_.connection());
    auto result = txn.exec(
        "SELECT id, name, city, country, latitude, longitude, source FROM stations ORDER BY city"
    );
    txn.commit();

    std::vector<Station> stations;
    for (const auto& row : result) {
        Station s;
        s.id = row["id"].as<int>();
        s.name = row["name"].as<std::string>();
        s.city = row["city"].as<std::string>();
        s.country = row["country"].as<std::string>();
        s.latitude = row["latitude"].as<double>();
        s.longitude = row["longitude"].as<double>();
        s.source = row["source"].as<std::string>();
        stations.push_back(std::move(s));
    }
    return stations;
}

bool Repository::insertObservation(const WeatherObservation& obs) {
    pqxx::work txn(db_.connection());

    auto result = txn.exec(
        "INSERT INTO weather_observations "
        "(station_id, observed_at, temperature_c, humidity_pct, pressure_hpa, "
        " wind_speed_ms, precipitation_mm, cloud_cover_pct, source) "
        "VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9) "
        "ON CONFLICT (station_id, observed_at, source) DO NOTHING "
        "RETURNING id",
        pqxx::params{obs.stationId, obs.observedAt,
                      obs.temperatureC, obs.humidityPct, obs.pressureHpa,
                      obs.windSpeedMs, obs.precipitationMm, obs.cloudCoverPct,
                      obs.source}
    );
    txn.commit();

    return !result.empty();
}

int Repository::insertObservationsBatch(const std::vector<WeatherObservation>& observations) {
    if (observations.empty()) return 0;

    pqxx::work txn(db_.connection());
    int insertedCount = 0;

    for (const auto& obs : observations) {
        auto result = txn.exec(
            "INSERT INTO weather_observations "
            "(station_id, observed_at, temperature_c, humidity_pct, pressure_hpa, "
            " wind_speed_ms, precipitation_mm, cloud_cover_pct, source) "
            "VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9) "
            "ON CONFLICT (station_id, observed_at, source) DO NOTHING "
            "RETURNING id",
            pqxx::params{obs.stationId, obs.observedAt,
                          obs.temperatureC, obs.humidityPct, obs.pressureHpa,
                          obs.windSpeedMs, obs.precipitationMm, obs.cloudCoverPct,
                          obs.source}
        );
        if (!result.empty()) insertedCount++;
    }

    txn.commit();
    return insertedCount;
}

std::vector<WeatherObservation> Repository::getObservations(
    int stationId, const std::string& fromDate, const std::string& toDate)
{
    pqxx::work txn(db_.connection());
    auto result = txn.exec(
        "SELECT id, station_id, observed_at, temperature_c, humidity_pct, pressure_hpa, "
        "       wind_speed_ms, precipitation_mm, cloud_cover_pct, source "
        "FROM weather_observations "
        "WHERE station_id = $1 AND observed_at >= $2 AND observed_at < $3 "
        "ORDER BY observed_at",
        pqxx::params{stationId, fromDate, toDate}
    );
    txn.commit();

    std::vector<WeatherObservation> observations;
    for (const auto& row : result) {
        WeatherObservation obs;
        obs.id = row["id"].as<long long>();
        obs.stationId = row["station_id"].as<int>();
        obs.observedAt = row["observed_at"].as<std::string>();
        obs.temperatureC = row["temperature_c"].is_null()
            ? std::nullopt : std::optional(row["temperature_c"].as<double>());
        obs.humidityPct = row["humidity_pct"].is_null()
            ? std::nullopt : std::optional(row["humidity_pct"].as<double>());
        obs.pressureHpa = row["pressure_hpa"].is_null()
            ? std::nullopt : std::optional(row["pressure_hpa"].as<double>());
        obs.windSpeedMs = row["wind_speed_ms"].is_null()
            ? std::nullopt : std::optional(row["wind_speed_ms"].as<double>());
        obs.precipitationMm = row["precipitation_mm"].is_null()
            ? std::nullopt : std::optional(row["precipitation_mm"].as<double>());
        obs.cloudCoverPct = row["cloud_cover_pct"].is_null()
            ? std::nullopt : std::optional(row["cloud_cover_pct"].as<double>());
        obs.source = row["source"].as<std::string>();
        observations.push_back(std::move(obs));
    }
    return observations;
}

void Repository::insertAnomaly(const Anomaly& anomaly) {
    pqxx::work txn(db_.connection());
    txn.exec(
        "INSERT INTO anomalies "
        "(station_id, observed_at, metric, value, expected_value, deviation, "
        " anomaly_type, detection_method) "
        "VALUES ($1, $2, $3, $4, $5, $6, $7, $8)",
        pqxx::params{anomaly.stationId, anomaly.observedAt, anomaly.metric, anomaly.value,
                      anomaly.expectedValue, anomaly.deviation,
                      anomaly.anomalyType, anomaly.detectionMethod}
    );
    txn.commit();
}

std::vector<Anomaly> Repository::getAnomalies(
    int stationId, const std::string& fromDate, const std::string& toDate)
{
    pqxx::work txn(db_.connection());
    auto result = txn.exec(
        "SELECT id, station_id, observed_at, metric, value, expected_value, "
        "       deviation, anomaly_type, detection_method "
        "FROM anomalies "
        "WHERE station_id = $1 AND observed_at >= $2 AND observed_at < $3 "
        "ORDER BY observed_at",
        pqxx::params{stationId, fromDate, toDate}
    );
    txn.commit();

    std::vector<Anomaly> anomalies;
    for (const auto& row : result) {
        Anomaly a;
        a.id = row["id"].as<long long>();
        a.stationId = row["station_id"].as<int>();
        a.observedAt = row["observed_at"].as<std::string>();
        a.metric = row["metric"].as<std::string>();
        a.value = row["value"].as<double>();
        a.expectedValue = row["expected_value"].is_null()
            ? std::nullopt : std::optional(row["expected_value"].as<double>());
        a.deviation = row["deviation"].is_null()
            ? std::nullopt : std::optional(row["deviation"].as<double>());
        a.anomalyType = row["anomaly_type"].is_null() ? "" : row["anomaly_type"].as<std::string>();
        a.detectionMethod = row["detection_method"].is_null() ? "" : row["detection_method"].as<std::string>();
        anomalies.push_back(std::move(a));
    }
    return anomalies;
}

void Repository::upsertForecast(const Forecast& forecast) {
    pqxx::work txn(db_.connection());
    txn.exec(
        "INSERT INTO forecasts "
        "(station_id, target_date, metric, predicted_value, predicted_value_min, "
        " predicted_value_max, model_name) "
        "VALUES ($1, $2, $3, $4, $5, $6, $7) "
        "ON CONFLICT (station_id, target_date, metric, model_name) DO UPDATE SET "
        "  predicted_value = EXCLUDED.predicted_value, "
        "  predicted_value_min = EXCLUDED.predicted_value_min, "
        "  predicted_value_max = EXCLUDED.predicted_value_max",
        pqxx::params{forecast.stationId, forecast.targetDate, forecast.metric,
                      forecast.predictedValue, forecast.predictedValueMin,
                      forecast.predictedValueMax, forecast.modelName}
    );
    txn.commit();
}

std::vector<Forecast> Repository::getForecasts(int stationId, const std::string& metric) {
    pqxx::work txn(db_.connection());
    auto result = txn.exec(
        "SELECT id, station_id, target_date, metric, predicted_value, "
        "       predicted_value_min, predicted_value_max, model_name "
        "FROM forecasts "
        "WHERE station_id = $1 AND metric = $2 "
        "ORDER BY target_date",
        pqxx::params{stationId, metric}
    );
    txn.commit();

    std::vector<Forecast> forecasts;
    for (const auto& row : result) {
        Forecast f;
        f.id = row["id"].as<long long>();
        f.stationId = row["station_id"].as<int>();
        f.targetDate = row["target_date"].as<std::string>();
        f.metric = row["metric"].as<std::string>();
        f.predictedValue = row["predicted_value"].as<double>();
        f.predictedValueMin = row["predicted_value_min"].is_null()
            ? std::nullopt : std::optional(row["predicted_value_min"].as<double>());
        f.predictedValueMax = row["predicted_value_max"].is_null()
            ? std::nullopt : std::optional(row["predicted_value_max"].as<double>());
        f.modelName = row["model_name"].as<std::string>();
        forecasts.push_back(std::move(f));
    }
    return forecasts;
}

void Repository::logEtlEvent(
    const std::string& runId,
    const std::string& source,
    std::optional<int> stationId,
    const std::string& status,
    const std::string& message,
    int rowsLoaded)
{
    pqxx::work txn(db_.connection());
    txn.exec(
        "INSERT INTO etl_log (run_id, source, station_id, status, message, rows_loaded) "
        "VALUES ($1, $2, $3, $4, $5, $6)",
        pqxx::params{runId, source, stationId, status, message, rowsLoaded}
    );
    txn.commit();
}

void Repository::upsertAggregate(const WeatherAggregate& aggregate) {
    pqxx::work txn(db_.connection());
    txn.exec(
        "INSERT INTO weather_aggregates "
        "(station_id, period_type, period_start, avg_temp, min_temp, max_temp, "
        " total_precip_mm, avg_humidity_pct, avg_pressure_hpa, avg_wind_speed_ms) "
        "VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9, $10) "
        "ON CONFLICT (station_id, period_type, period_start) DO UPDATE SET "
        "  avg_temp = EXCLUDED.avg_temp, "
        "  min_temp = EXCLUDED.min_temp, "
        "  max_temp = EXCLUDED.max_temp, "
        "  total_precip_mm = EXCLUDED.total_precip_mm, "
        "  avg_humidity_pct = EXCLUDED.avg_humidity_pct, "
        "  avg_pressure_hpa = EXCLUDED.avg_pressure_hpa, "
        "  avg_wind_speed_ms = EXCLUDED.avg_wind_speed_ms, "
        "  computed_at = now()",
        pqxx::params{aggregate.stationId, aggregate.periodType, aggregate.periodStart,
                      aggregate.avgTemp, aggregate.minTemp, aggregate.maxTemp,
                      aggregate.totalPrecipMm, aggregate.avgHumidityPct,
                      aggregate.avgPressureHpa, aggregate.avgWindSpeedMs}
    );
    txn.commit();
}

}
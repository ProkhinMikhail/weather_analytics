#include "etl/Loader.h"

#include <random>
#include <sstream>
#include <iomanip>

namespace weather::etl {

Loader::Loader(
    std::shared_ptr<DataSource> dataSource,
    db::Repository& repository,
    Validator validator,
    Transformer transformer)
    : dataSource_(std::move(dataSource))
    , repository_(repository)
    , validator_(std::move(validator))
    , transformer_(std::move(transformer))
{}

std::string Loader::generateRunId() const {
    static thread_local std::mt19937_64 rng{std::random_device{}()};
    std::uniform_int_distribution<uint64_t> dist;

    std::ostringstream oss;
    oss << std::hex << std::setfill('0')
        << std::setw(16) << dist(rng)
        << std::setw(16) << dist(rng);
    return oss.str();
}

LoadResult Loader::run(
    int stationId,
    double latitude,
    double longitude,
    const std::string& fromDate,
    const std::string& toDate)
{
    LoadResult result;
    result.runId = generateRunId();

    std::string source = dataSource_->sourceName();

    repository_.logEtlEvent(
        result.runId, source, stationId, "started",
        "Loading data for station_id=" + std::to_string(stationId) +
        " from " + fromDate + " to " + toDate);

    try {
        // 1. Загрузка из внешнего источника
        auto rawObservations = dataSource_->fetchHistorical(latitude, longitude, fromDate, toDate);
        result.totalFetched = static_cast<int>(rawObservations.size());

        // 2. Валидация
        auto validationResult = validator_.validate(rawObservations);
        result.totalRejected = static_cast<int>(validationResult.rejected.size());

        // 3. Трансформация (единицы измерения, формат timestamp, привязка к станции)
        auto transformed = transformer_.transform(validationResult.valid, stationId, source);

        // 4. Сохранение в БД (insertObservationsBatch уже защищён от дублей через ON CONFLICT)
        int inserted = repository_.insertObservationsBatch(transformed);
        result.totalInserted = inserted;
        result.totalSkippedAsDuplicate = static_cast<int>(transformed.size()) - inserted;

        result.success = true;

        repository_.logEtlEvent(
            result.runId, source, stationId, "success",
            "Fetched=" + std::to_string(result.totalFetched) +
            ", rejected=" + std::to_string(result.totalRejected) +
            ", inserted=" + std::to_string(result.totalInserted) +
            ", duplicates=" + std::to_string(result.totalSkippedAsDuplicate),
            result.totalInserted);

    } catch (const std::exception& e) {
        result.success = false;
        result.errorMessage = e.what();

        repository_.logEtlEvent(
            result.runId, source, stationId, "failed",
            std::string("ETL run failed: ") + e.what());
    }

    return result;
}

}
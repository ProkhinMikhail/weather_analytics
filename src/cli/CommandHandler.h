#pragma once

#include "config/Config.h"
#include "db/Database.h"
#include "db/Repository.h"
#include "analytics/Aggregator.h"
#include "forecast/ForecastModel.h"

#include <string>
#include <vector>
#include <optional>

namespace weather::cli {

struct LoadArgs {
    std::string city;
    std::optional<double> latitude;
    std::optional<double> longitude;
    std::optional<std::string> country;
    std::string fromDate;
    std::string toDate;
};

struct AggregateArgs {
    std::string city;
    std::string fromDate;
    std::string toDate;
    std::string period;
};

struct AnomalyArgs {
    std::string city;
    std::string fromDate;
    std::string toDate;
};

struct ForecastArgs {
    std::string city;
    std::string fromDate;
    std::string toDate;
    std::string metric = "temperature";
    std::string model;
    int horizonDays = 7;
};

struct CompareArgs {
    std::vector<std::string> cities;
    std::string fromDate;
    std::string toDate;
};

struct ReportArgs {
    std::string city;
    std::string fromDate;
    std::string toDate;
    std::string forecastMetric = "temperature";
    std::string forecastModel = "linear_regression";
    int forecastHorizonDays = 7;
    std::optional<std::string> outputPath;
};

class CommandHandler {
public:
    CommandHandler(config::Config& config, db::Database& database, db::Repository& repository);

    int handleLoad(const LoadArgs& args);
    int handleAggregate(const AggregateArgs& args);
    int handleDetectAnomalies(const AnomalyArgs& args);
    int handleForecast(const ForecastArgs& args);
    int handleCompare(const CompareArgs& args);
    int handleReport(const ReportArgs& args);
    int handleListStations();

private:
    config::Config& config_;
    db::Database& database_;
    db::Repository& repository_;

    std::optional<db::Station> findStation(const std::string& city);

    std::optional<forecast::TimeSeriesPoint> extractMetricPoint(
        const analytics::AggregateResult& agg, const std::string& metric) const;

    db::Station resolveOrCreateStation(
        const std::string& city,
        std::optional<double> latitude,
        std::optional<double> longitude,
        std::optional<std::string> country);
};

}
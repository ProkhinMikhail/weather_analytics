#include "cli/CommandHandler.h"

#include "etl/OpenMeteoClient.h"
#include "etl/Loader.h"

#include "analytics/Aggregator.h"
#include "analytics/AnomalyDetector.h"
#include "analytics/ComparativeAnalyzer.h"

#include "forecast/MovingAverageModel.h"
#include "forecast/ExponentialSmoothingModel.h"
#include "forecast/LinearRegressionModel.h"

#include "report/CsvExporter.h"
#include "report/ReportRunner.h"

#include <iostream>
#include <iomanip>
#include <memory>
#include <stdexcept>
#include <algorithm>

namespace weather::cli {

CommandHandler::CommandHandler(
    config::Config& config, db::Database& database, db::Repository& repository)
    : config_(config), database_(database), repository_(repository)
{}

std::optional<db::Station> CommandHandler::findStation(const std::string& city) {
    return repository_.findStationByCity(city, "open-meteo");
}

db::Station CommandHandler::resolveOrCreateStation(
    const std::string& city,
    std::optional<double> latitude,
    std::optional<double> longitude,
    std::optional<std::string> country)
{
    auto existing = findStation(city);
    if (existing.has_value()) {
        return *existing;
    }

    if (!latitude.has_value() || !longitude.has_value()) {
        throw std::runtime_error(
            "Station \"" + city + "\" not found. Provide --lat and --lon to create it.");
    }

    db::Station station;
    station.city = city;
    station.name = city;
    station.country = country.value_or("");
    station.latitude = *latitude;
    station.longitude = *longitude;
    station.source = "open-meteo";

    return repository_.upsertStation(station);
}

int CommandHandler::handleLoad(const LoadArgs& args) {
    try {
        db::Station station = resolveOrCreateStation(
            args.city, args.latitude, args.longitude, args.country);

        std::cout << "Station: " << station.city
                   << " (id=" << station.id << ", lat=" << station.latitude
                   << ", lon=" << station.longitude << ")\n";

        auto dataSource = std::make_shared<etl::OpenMeteoClient>(config_.openMeteoBaseUrl());
        etl::Loader loader(dataSource, repository_);

        std::cout << "Loading data from " << args.fromDate << " to " << args.toDate << "...\n";
        auto result = loader.run(
            station.id, station.latitude, station.longitude, args.fromDate, args.toDate);

        if (!result.success) {
            std::cerr << "ETL failed: " << result.errorMessage << "\n";
            return 1;
        }

        std::cout << "Done. Fetched=" << result.totalFetched
                   << ", rejected=" << result.totalRejected
                   << ", inserted=" << result.totalInserted
                   << ", duplicates=" << result.totalSkippedAsDuplicate << "\n";
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

int CommandHandler::handleAggregate(const AggregateArgs& args) {
    try {
        auto stationOpt = findStation(args.city);
        if (!stationOpt.has_value()) {
            std::cerr << "Station \"" << args.city << "\" not found. Run 'load' first.\n";
            return 1;
        }

        analytics::PeriodType periodType;
        if (args.period == "day") periodType = analytics::PeriodType::Day;
        else if (args.period == "month") periodType = analytics::PeriodType::Month;
        else if (args.period == "year") periodType = analytics::PeriodType::Year;
        else {
            std::cerr << "Invalid --period value: " << args.period
                       << " (expected day|month|year)\n";
            return 1;
        }

        analytics::Aggregator aggregator(repository_);
        auto aggregates = aggregator.computeAggregates(
            stationOpt->id, args.fromDate, args.toDate, periodType);
        aggregator.persistAggregates(aggregates);

        std::cout << std::left << std::setw(12) << "Period"
                   << std::setw(10) << "AvgTemp"
                   << std::setw(10) << "MinTemp"
                   << std::setw(10) << "MaxTemp"
                   << std::setw(12) << "PrecipMm" << "\n";

        for (const auto& a : aggregates) {
            std::cout << std::left << std::setw(12) << a.periodStart
                       << std::setw(10) << (a.avgTemp ? std::to_string(*a.avgTemp) : "-")
                       << std::setw(10) << (a.minTemp ? std::to_string(*a.minTemp) : "-")
                       << std::setw(10) << (a.maxTemp ? std::to_string(*a.maxTemp) : "-")
                       << std::setw(12) << (a.totalPrecipMm ? std::to_string(*a.totalPrecipMm) : "-")
                       << "\n";
        }

        std::cout << "\nSaved " << aggregates.size() << " aggregate rows.\n";
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

int CommandHandler::handleDetectAnomalies(const AnomalyArgs& args) {
    try {
        auto stationOpt = findStation(args.city);
        if (!stationOpt.has_value()) {
            std::cerr << "Station \"" << args.city << "\" not found. Run 'load' first.\n";
            return 1;
        }

        analytics::AnomalyDetector detector(repository_);

        auto tempAnomalies = detector.detectTemperatureAnomalies(
            stationOpt->id, args.fromDate, args.toDate);
        auto windAnomalies = detector.detectWindAnomalies(
            stationOpt->id, args.fromDate, args.toDate);
        auto precipAnomalies = detector.detectPrecipitationAnomalies(
            stationOpt->id, args.fromDate, args.toDate);

        detector.persistAnomalies(tempAnomalies);
        detector.persistAnomalies(windAnomalies);
        detector.persistAnomalies(precipAnomalies);

        std::cout << "Anomalies found:\n"
                   << "  temperature: " << tempAnomalies.size() << "\n"
                   << "  wind: " << windAnomalies.size() << "\n"
                   << "  precipitation: " << precipAnomalies.size() << "\n";
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

std::optional<forecast::TimeSeriesPoint> CommandHandler::extractMetricPoint(
    const analytics::AggregateResult& agg, const std::string& metric) const
{
    std::optional<double> value;
    if (metric == "temperature")        value = agg.avgTemp;
    else if (metric == "humidity")      value = agg.avgHumidityPct;
    else if (metric == "pressure")      value = agg.avgPressureHpa;
    else if (metric == "wind_speed")    value = agg.avgWindSpeedMs;
    else if (metric == "precipitation") value = agg.totalPrecipMm;
    else return std::nullopt;

    if (!value.has_value()) return std::nullopt;
    return forecast::TimeSeriesPoint{agg.periodStart, *value};
}

int CommandHandler::handleForecast(const ForecastArgs& args) {
    try {
        auto stationOpt = findStation(args.city);
        if (!stationOpt.has_value()) {
            std::cerr << "Station \"" << args.city << "\" not found. Run 'load' first.\n";
            return 1;
        }

        analytics::Aggregator aggregator(repository_);
        auto dailyAggregates = aggregator.computeAggregates(
            stationOpt->id, args.fromDate, args.toDate, analytics::PeriodType::Day);

        std::vector<std::string> validMetrics = {
            "temperature", "humidity", "pressure", "wind_speed", "precipitation"};
        if (std::find(validMetrics.begin(), validMetrics.end(), args.metric) == validMetrics.end()) {
            std::cerr << "Invalid --metric value: " << args.metric
                    << " (expected temperature|humidity|pressure|wind_speed|precipitation)\n";
            return 1;
        }

        std::vector<forecast::TimeSeriesPoint> history;
        for (const auto& agg : dailyAggregates) {
            auto point = extractMetricPoint(agg, args.metric);
            if (point.has_value()) history.push_back(*point);
        }

        if (history.size() < 2) {
            std::cerr << "Not enough data to build a forecast for the given period.\n";
            return 1;
        }

        std::unique_ptr<forecast::ForecastModel> model;
        if (args.model == "moving_average") {
            model = std::make_unique<forecast::MovingAverageModel>();
        } else if (args.model == "exponential_smoothing") {
            model = std::make_unique<forecast::ExponentialSmoothingModel>();
        } else if (args.model == "linear_regression") {
            model = std::make_unique<forecast::LinearRegressionModel>();
        } else {
            std::cerr << "Invalid --model value: " << args.model
                       << " (expected moving_average|exponential_smoothing|linear_regression)\n";
            return 1;
        }

        auto points = model->forecast(history, args.horizonDays);

        std::cout << "Forecast (" << model->modelName() << "):\n";
        std::cout << std::left << std::setw(14) << "Date"
                   << std::setw(10) << "Predicted"
                   << std::setw(10) << "Min"
                   << std::setw(10) << "Max" << "\n";

        for (const auto& p : points) {
            db::Forecast dto;
            dto.stationId = stationOpt->id;
            dto.targetDate = p.targetDate;
            dto.metric = args.metric;
            dto.predictedValue = p.predictedValue;
            dto.predictedValueMin = p.predictedMin;
            dto.predictedValueMax = p.predictedMax;
            dto.modelName = model->modelName();
            repository_.upsertForecast(dto);

            std::cout << std::left << std::setw(14) << p.targetDate
                       << std::setw(10) << p.predictedValue
                       << std::setw(10) << (p.predictedMin ? std::to_string(*p.predictedMin) : "-")
                       << std::setw(10) << (p.predictedMax ? std::to_string(*p.predictedMax) : "-")
                       << "\n";
        }

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

int CommandHandler::handleCompare(const CompareArgs& args) {
    try {
        std::vector<int> stationIds;
        for (const auto& city : args.cities) {
            auto stationOpt = findStation(city);
            if (!stationOpt.has_value()) {
                std::cerr << "Warning: station \"" << city << "\" not found, skipping.\n";
                continue;
            }
            stationIds.push_back(stationOpt->id);
        }

        if (stationIds.size() < 2) {
            std::cerr << "Need at least 2 existing stations to compare.\n";
            return 1;
        }

        analytics::ComparativeAnalyzer comparator(repository_);
        auto summaries = comparator.compareStations(stationIds, args.fromDate, args.toDate);

        std::cout << std::left << std::setw(15) << "City"
            << std::setw(10) << "AvgTemp"
            << std::setw(10) << "MinTemp"
            << std::setw(10) << "MaxTemp"
            << std::setw(12) << "PrecipMm"
            << std::setw(10) << "Wind"
            << std::setw(10) << "Pressure" << "\n";

        for (const auto& s : summaries) {
            std::cout << std::left << std::setw(15) << s.city
                << std::setw(10) << (s.avgTemp ? std::to_string(*s.avgTemp) : "-")
                << std::setw(10) << (s.minTemp ? std::to_string(*s.minTemp) : "-")
                << std::setw(10) << (s.maxTemp ? std::to_string(*s.maxTemp) : "-")
                << std::setw(12) << (s.totalPrecipMm ? std::to_string(*s.totalPrecipMm) : "-")
                << std::setw(10) << (s.avgWindSpeedMs ? std::to_string(*s.avgWindSpeedMs) : "-")
                << std::setw(10) << (s.avgPressureHpa ? std::to_string(*s.avgPressureHpa) : "-")
                << "\n";
        }

        auto warmest = comparator.warmest(summaries);
        auto coldest = comparator.coldest(summaries);
        auto wettest = comparator.wettest(summaries);
        auto driest = comparator.driest(summaries);
        auto windiest = comparator.windiest(summaries);
        auto mostHumid = comparator.mostHumid(summaries);

        if (warmest) std::cout << "\nWarmest: " << warmest->city << "\n";
        if (coldest) std::cout << "Coldest: " << coldest->city << "\n";
        if (wettest) std::cout << "Wettest: " << wettest->city << "\n";
        if (driest) std::cout << "Driest: " << driest->city << "\n";
        if (windiest) std::cout << "Windiest: " << windiest->city << "\n";
        if (mostHumid) std::cout << "Most humid: " << mostHumid->city << "\n";

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

int CommandHandler::handleReport(const ReportArgs& args) {
    try {
        auto stationOpt = findStation(args.city);
        if (!stationOpt.has_value()) {
            std::cerr << "Station \"" << args.city << "\" not found. Run 'load' first.\n";
            return 1;
        }

        std::cout << "Building report data for " << args.city
                   << " (" << args.fromDate << " - " << args.toDate << ")...\n";

        analytics::Aggregator aggregator(repository_);
        auto monthlyAggregates = aggregator.computeAggregates(
            stationOpt->id, args.fromDate, args.toDate, analytics::PeriodType::Month);

        analytics::AnomalyDetector detector(repository_);
        auto anomalies = detector.detectTemperatureAnomalies(
            stationOpt->id, args.fromDate, args.toDate);

        auto dailyAggregates = aggregator.computeAggregates(
            stationOpt->id, args.fromDate, args.toDate, analytics::PeriodType::Day);

        std::vector<forecast::TimeSeriesPoint> history;
        for (const auto& agg : dailyAggregates) {
            auto point = extractMetricPoint(agg, args.forecastMetric);
            if (point.has_value()) history.push_back(*point);
        }

        std::vector<forecast::ForecastPoint> forecastPoints;
        if (history.size() >= 2) {
            std::unique_ptr<forecast::ForecastModel> model;
            if (args.forecastModel == "moving_average") {
                model = std::make_unique<forecast::MovingAverageModel>();
            } else if (args.forecastModel == "exponential_smoothing") {
                model = std::make_unique<forecast::ExponentialSmoothingModel>();
            } else {
                model = std::make_unique<forecast::LinearRegressionModel>();
            }
            forecastPoints = model->forecast(history, args.forecastHorizonDays);
        }

        report::CsvExporter exporter(config_.dataExportsDir());

        std::string tempCsv = exporter.exportAggregates(
            monthlyAggregates, "temperature_monthly.csv");
        std::string anomaliesCsv = exporter.exportAnomalies(anomalies, "anomalies.csv");
        std::string forecastCsv = exporter.exportForecast(
            forecastPoints, "forecast_" + args.forecastMetric + ".csv");

        report::ReportManifest manifest;
        manifest.title = "Weather Analytics Report: " + args.city +
                          ", " + args.fromDate + " — " + args.toDate;
        manifest.city = args.city;
        manifest.periodFrom = args.fromDate;
        manifest.periodTo = args.toDate;
        manifest.forecastMetric = args.forecastMetric;

        manifest.sections.push_back({
            "Monthly Average Temperature", tempCsv, "line",
            "period_start", {"avg_temp", "min_temp", "max_temp"}
        });
        manifest.sections.push_back({
            "Monthly Precipitation", tempCsv, "bar",
            "period_start", {"total_precip_mm"}
        });

        manifest.anomaliesCsv = anomaliesCsv;
        if (!forecastPoints.empty()) {
            manifest.forecastCsv = forecastCsv;
        }

        std::string manifestPath = exporter.writeManifest(manifest);

        std::string outputPdfPath = args.outputPath.value_or(
            config_.pdfOutputDir() + "/" + args.city + "_report.pdf");

        report::ReportRunner runner(config_.pythonExecutable(), config_.reportScriptPath());

        std::cout << "Generating PDF report...\n";
        auto runResult = runner.run(manifestPath, outputPdfPath);

        if (!runResult.success) {
            std::cerr << "Report generation failed (exit code " << runResult.exitCode << "):\n"
                       << runResult.output << "\n";
            return 1;
        }

        std::cout << "Report generated: " << outputPdfPath << "\n";
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

int CommandHandler::handleListStations() {
    auto stations = repository_.listStations();

    if (stations.empty()) {
        std::cout << "No stations in the database yet.\n";
        return 0;
    }

    std::cout << std::left << std::setw(5) << "ID"
               << std::setw(20) << "City"
               << std::setw(15) << "Country"
               << std::setw(12) << "Lat"
               << std::setw(12) << "Lon" << "\n";

    for (const auto& s : stations) {
        std::cout << std::left << std::setw(5) << s.id
                   << std::setw(20) << s.city
                   << std::setw(15) << s.country
                   << std::setw(12) << s.latitude
                   << std::setw(12) << s.longitude << "\n";
    }

    return 0;
}

}
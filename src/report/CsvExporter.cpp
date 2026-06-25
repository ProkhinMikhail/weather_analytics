#include "report/CsvExporter.h"

#include <nlohmann/json.hpp>

#include <fstream>
#include <filesystem>
#include <stdexcept>
#include <sstream>

namespace weather::report {

using json = nlohmann::json;

CsvExporter::CsvExporter(std::string exportDir) : exportDir_(std::move(exportDir)) {
    std::filesystem::create_directories(exportDir_);
}

std::string CsvExporter::fullPath(const std::string& filename) const {
    return (std::filesystem::path(exportDir_) / filename).string();
}

std::string CsvExporter::csvEscape(const std::string& field) {
    bool needsQuoting = field.find(',') != std::string::npos
        || field.find('"') != std::string::npos
        || field.find('\n') != std::string::npos;

    if (!needsQuoting) return field;

    std::string escaped = field;
    size_t pos = 0;
    while ((pos = escaped.find('"', pos)) != std::string::npos) {
        escaped.insert(pos, "\"");
        pos += 2;
    }
    return "\"" + escaped + "\"";
}

std::string CsvExporter::formatOptionalDouble(const std::optional<double>& value) {
    if (!value.has_value()) return "";
    std::ostringstream oss;
    oss << *value;
    return oss.str();
}

std::string CsvExporter::exportAggregates(
    const std::vector<analytics::AggregateResult>& aggregates,
    const std::string& filename)
{
    std::string path = fullPath(filename);
    std::ofstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open file for writing: " + path);
    }

    file << "period_start,avg_temp,min_temp,max_temp,total_precip_mm,"
            "avg_humidity_pct,avg_pressure_hpa,avg_wind_speed_ms\n";

    for (const auto& a : aggregates) {
        file << csvEscape(a.periodStart) << ","
             << formatOptionalDouble(a.avgTemp) << ","
             << formatOptionalDouble(a.minTemp) << ","
             << formatOptionalDouble(a.maxTemp) << ","
             << formatOptionalDouble(a.totalPrecipMm) << ","
             << formatOptionalDouble(a.avgHumidityPct) << ","
             << formatOptionalDouble(a.avgPressureHpa) << ","
             << formatOptionalDouble(a.avgWindSpeedMs) << "\n";
    }

    return filename;
}

std::string CsvExporter::exportAnomalies(
    const std::vector<db::Anomaly>& anomalies,
    const std::string& filename)
{
    std::string path = fullPath(filename);
    std::ofstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open file for writing: " + path);
    }

    file << "observed_at,metric,value,expected_value,deviation,anomaly_type,detection_method\n";

    for (const auto& a : anomalies) {
        file << csvEscape(a.observedAt) << ","
             << csvEscape(a.metric) << ","
             << a.value << ","
             << formatOptionalDouble(a.expectedValue) << ","
             << formatOptionalDouble(a.deviation) << ","
             << csvEscape(a.anomalyType) << ","
             << csvEscape(a.detectionMethod) << "\n";
    }

    return filename;
}

std::string CsvExporter::exportForecast(
    const std::vector<forecast::ForecastPoint>& points,
    const std::string& filename)
{
    std::string path = fullPath(filename);
    std::ofstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open file for writing: " + path);
    }

    file << "target_date,predicted_value,predicted_min,predicted_max\n";

    for (const auto& p : points) {
        file << csvEscape(p.targetDate) << ","
             << p.predictedValue << ","
             << formatOptionalDouble(p.predictedMin) << ","
             << formatOptionalDouble(p.predictedMax) << "\n";
    }

    return filename;
}

std::string CsvExporter::exportStationComparison(
    const std::vector<analytics::StationSummary>& summaries,
    const std::string& filename)
{
    std::string path = fullPath(filename);
    std::ofstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open file for writing: " + path);
    }

    file << "city,avg_temp,min_temp,max_temp,total_precip_mm,avg_humidity_pct,"
          "avg_wind_speed_ms,avg_pressure_hpa,sample_count\n";
    for (const auto& s : summaries) {
        file << csvEscape(s.city) << ","
             << formatOptionalDouble(s.avgTemp) << ","
             << formatOptionalDouble(s.minTemp) << ","
             << formatOptionalDouble(s.maxTemp) << ","
             << formatOptionalDouble(s.totalPrecipMm) << ","
             << formatOptionalDouble(s.avgHumidityPct) << ","
             << formatOptionalDouble(s.avgWindSpeedMs) << ","
             << formatOptionalDouble(s.avgPressureHpa) << ","
             << s.sampleCount << "\n";
    }

    return filename;
}

std::string CsvExporter::writeManifest(const ReportManifest& manifest) {
    json sectionsJson = json::array();
    for (const auto& section : manifest.sections) {
        sectionsJson.push_back({
            {"title", section.title},
            {"csv_file", section.csvFile},
            {"chart_type", section.chartType},
            {"x_field", section.xField},
            {"y_fields", section.yFields}
        });
    }

    json manifestJson = {
        {"title", manifest.title},
        {"city", manifest.city},
        {"period_from", manifest.periodFrom},
        {"period_to", manifest.periodTo},
        {"sections", sectionsJson}
    };

    if (manifest.anomaliesCsv.has_value()) {
        manifestJson["anomalies_csv"] = *manifest.anomaliesCsv;
    }
    if (manifest.forecastCsv.has_value()) {
        manifestJson["forecast_csv"] = *manifest.forecastCsv;
    }
    if (manifest.comparisonCsv.has_value()) {
        manifestJson["comparison_csv"] = *manifest.comparisonCsv;
    }

    if (manifest.forecastMetric.has_value()) {
        manifestJson["forecast_metric"] = *manifest.forecastMetric;
    }

    std::string path = fullPath("manifest.json");
    std::ofstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open manifest file for writing: " + path);
    }
    file << manifestJson.dump(2);

    return path;
}

}
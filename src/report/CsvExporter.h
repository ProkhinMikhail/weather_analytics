#pragma once

#include "db/Repository.h"
#include "analytics/Aggregator.h"
#include "analytics/ComparativeAnalyzer.h"
#include "forecast/ForecastModel.h"

#include <string>
#include <vector>
#include <optional>

namespace weather::report {

struct ManifestSection {
    std::string title;
    std::string csvFile;
    std::string chartType;
    std::string xField;
    std::vector<std::string> yFields;
};

struct ReportManifest {
    std::string title;
    std::string city;
    std::string periodFrom;
    std::string periodTo;
    std::vector<ManifestSection> sections;
    std::optional<std::string> anomaliesCsv;
    std::optional<std::string> forecastCsv;
    std::optional<std::string> forecastMetric;
    std::optional<std::string> comparisonCsv;
};

class CsvExporter {
public:
    explicit CsvExporter(std::string exportDir);

    std::string exportAggregates(
        const std::vector<analytics::AggregateResult>& aggregates,
        const std::string& filename);

    std::string exportAnomalies(
        const std::vector<db::Anomaly>& anomalies,
        const std::string& filename);

    std::string exportForecast(
        const std::vector<forecast::ForecastPoint>& points,
        const std::string& filename);

    std::string exportStationComparison(
        const std::vector<analytics::StationSummary>& summaries,
        const std::string& filename);

    std::string writeManifest(const ReportManifest& manifest);

    const std::string& exportDir() const { return exportDir_; }

private:
    std::string exportDir_;

    std::string fullPath(const std::string& filename) const;

    static std::string csvEscape(const std::string& field);
    static std::string formatOptionalDouble(const std::optional<double>& value);
};

}
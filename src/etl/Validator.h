#pragma once

#include "etl/DataSource.h"

#include <vector>
#include <string>

namespace weather::etl {

struct ValidationIssue {
    std::string observedAtRaw;
    std::string reason;
};

struct ValidationResult {
    std::vector<RawObservation> valid;
    std::vector<ValidationIssue> rejected;
};

struct ValidationRanges {
    double minTempC = -90.0;
    double maxTempC = 60.0;
    double minHumidityPct = 0.0;
    double maxHumidityPct = 100.0;
    double minPressureHpa = 850.0;
    double maxPressureHpa = 1100.0;
    double minWindSpeedMs = 0.0;
    double maxWindSpeedMs = 150.0;
    double minPrecipitationMm = 0.0;
    double maxPrecipitationMm = 500.0;
    double minCloudCoverPct = 0.0;
    double maxCloudCoverPct = 100.0;
};

class Validator {
public:
    explicit Validator(ValidationRanges ranges = {});

    ValidationResult validate(const std::vector<RawObservation>& observations) const;

private:
    ValidationRanges ranges_;

    std::optional<double> checkRange(
        std::optional<double> value,
        double min, double max,
        const std::string& fieldName,
        const std::string& observedAtRaw,
        std::vector<ValidationIssue>& issues) const;
};

}
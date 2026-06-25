#pragma once

#include "etl/DataSource.h"
#include "db/Repository.h"

#include <vector>
#include <string>

namespace weather::etl {

class Transformer {
public:
    Transformer() = default;

    std::vector<db::WeatherObservation> transform(
        const std::vector<RawObservation>& observations,
        int stationId,
        const std::string& source) const;

private:
    std::optional<double> normalizeWindSpeed(
        std::optional<double> value, const std::string& unit) const;

    std::string normalizeTimestamp(const std::string& raw) const;
};

}
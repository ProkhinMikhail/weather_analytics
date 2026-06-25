#pragma once

#include "etl/DataSource.h"

#include <string>

namespace weather::etl {

class OpenMeteoClient : public DataSource {
public:
    explicit OpenMeteoClient(std::string baseUrl);

    std::vector<RawObservation> fetchHistorical(
        double latitude,
        double longitude,
        const std::string& fromDate,
        const std::string& toDate) override;

    std::string sourceName() const override { return "open-meteo"; }

private:
    std::string baseUrl_;

    std::string buildRequestUrl(
        double latitude,
        double longitude,
        const std::string& fromDate,
        const std::string& toDate) const;
};

}
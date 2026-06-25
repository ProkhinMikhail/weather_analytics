#include "etl/OpenMeteoClient.h"

#include <cpr/cpr.h>
#include <nlohmann/json.hpp>

#include <stdexcept>
#include <sstream>

namespace weather::etl {

using json = nlohmann::json;

OpenMeteoClient::OpenMeteoClient(std::string baseUrl) : baseUrl_(std::move(baseUrl)) {}

std::string OpenMeteoClient::buildRequestUrl(
    double latitude,
    double longitude,
    const std::string& fromDate,
    const std::string& toDate) const
{
    std::ostringstream url;
    url << baseUrl_
        << "?latitude=" << latitude
        << "&longitude=" << longitude
        << "&start_date=" << fromDate
        << "&end_date=" << toDate
        << "&hourly=temperature_2m,relative_humidity_2m,pressure_msl,"
              "wind_speed_10m,precipitation,cloud_cover"
        << "&wind_speed_unit=ms"
        << "&timezone=UTC";
    return url.str();
}

std::vector<RawObservation> OpenMeteoClient::fetchHistorical(
    double latitude,
    double longitude,
    const std::string& fromDate,
    const std::string& toDate)
{
    std::string url = buildRequestUrl(latitude, longitude, fromDate, toDate);

    cpr::Response response = cpr::Get(cpr::Url{url}, cpr::Timeout{30000});

    if (response.status_code != 200) {
        throw std::runtime_error(
            "Open-Meteo request failed, status=" + std::to_string(response.status_code) +
            ", body=" + response.text);
    }

    json body;
    try {
        body = json::parse(response.text);
    } catch (const json::parse_error& e) {
        throw std::runtime_error(std::string("Failed to parse Open-Meteo response: ") + e.what());
    }

    if (!body.contains("hourly")) {
        throw std::runtime_error("Open-Meteo response missing 'hourly' field: " + response.text);
    }

    const auto& hourly = body["hourly"];
    if (!hourly.contains("time")) {
        throw std::runtime_error("Open-Meteo response missing 'hourly.time' field");
    }

    const auto& times = hourly["time"];
    size_t n = times.size();

    auto getOptional = [&](const char* field, size_t index) -> std::optional<double> {
        if (!hourly.contains(field)) return std::nullopt;
        const auto& arr = hourly[field];
        if (index >= arr.size() || arr[index].is_null()) return std::nullopt;
        return arr[index].get<double>();
    };

    std::vector<RawObservation> result;
    result.reserve(n);

    for (size_t i = 0; i < n; ++i) {
        RawObservation obs;
        obs.observedAtRaw = times[i].get<std::string>();
        obs.temperatureC = getOptional("temperature_2m", i);
        obs.humidityPct = getOptional("relative_humidity_2m", i);
        obs.pressureHpa = getOptional("pressure_msl", i);
        obs.windSpeedRaw = getOptional("wind_speed_10m", i);
        obs.windSpeedUnit = "ms";
        obs.precipitationMm = getOptional("precipitation", i);
        obs.cloudCoverPct = getOptional("cloud_cover", i);

        result.push_back(std::move(obs));
    }

    return result;
}

}
#pragma once

#include "db/Repository.h"

#include <vector>
#include <optional>
#include <cmath>

namespace weather::analytics::stats {

template <typename Getter>
std::optional<double> average(const std::vector<db::WeatherObservation>& obs, Getter getter) {
    double sum = 0.0;
    int count = 0;
    for (const auto& o : obs) {
        auto v = getter(o);
        if (v.has_value()) {
            sum += *v;
            ++count;
        }
    }
    if (count == 0) return std::nullopt;
    return sum / count;
}

template <typename Getter>
std::optional<double> minValue(const std::vector<db::WeatherObservation>& obs, Getter getter) {
    std::optional<double> result;
    for (const auto& o : obs) {
        auto v = getter(o);
        if (v.has_value() && (!result.has_value() || *v < *result)) {
            result = v;
        }
    }
    return result;
}

template <typename Getter>
std::optional<double> maxValue(const std::vector<db::WeatherObservation>& obs, Getter getter) {
    std::optional<double> result;
    for (const auto& o : obs) {
        auto v = getter(o);
        if (v.has_value() && (!result.has_value() || *v > *result)) {
            result = v;
        }
    }
    return result;
}

template <typename Getter>
std::optional<double> sumValue(const std::vector<db::WeatherObservation>& obs, Getter getter) {
    double sum = 0.0;
    int count = 0;
    for (const auto& o : obs) {
        auto v = getter(o);
        if (v.has_value()) {
            sum += *v;
            ++count;
        }
    }
    if (count == 0) return std::nullopt;
    return sum;
}

template <typename Getter>
std::optional<double> standardDeviation(
    const std::vector<db::WeatherObservation>& obs, Getter getter, double mean)
{
    double sumSq = 0.0;
    int count = 0;
    for (const auto& o : obs) {
        auto v = getter(o);
        if (v.has_value()) {
            double diff = *v - mean;
            sumSq += diff * diff;
            ++count;
        }
    }
    if (count < 2) return std::nullopt;
    return std::sqrt(sumSq / count);
}

}
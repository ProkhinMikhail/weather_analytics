cmake_minimum_required(VERSION 3.20)
project(weather_analytics LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_C_COMPILER gcc)
set(CMAKE_CXX_COMPILER g++)

set(VCPKG_TARGET_TRIPLET "x64-mingw-dynamic" CACHE STRING "")
set(VCPKG_HOST_TRIPLET "x64-mingw-dynamic" CACHE STRING "")

find_package(libpqxx CONFIG REQUIRED)
find_package(cpr CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(CLI11 CONFIG REQUIRED)

add_executable(weather_analytics
    src/main.cpp

    src/config/Config.cpp

    src/db/Database.cpp
    src/db/Repository.cpp

    src/etl/OpenMeteoClient.cpp
    src/etl/Loader.cpp
    src/etl/Validator.cpp
    src/etl/Transformer.cpp

    src/analytics/Aggregator.cpp
    src/analytics/TrendAnalyzer.cpp
    src/analytics/AnomalyDetector.cpp
    src/analytics/ComparativeAnalyzer.cpp

    src/forecast/MovingAverageModel.cpp
    src/forecast/ExponentialSmoothingModel.cpp
    src/forecast/LinearRegressionModel.cpp

    src/report/CsvExporter.cpp
    src/report/ReportRunner.cpp

    src/cli/CommandHandler.cpp
)

target_include_directories(weather_analytics PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(weather_analytics PRIVATE
    libpqxx::pqxx
    cpr::cpr
    nlohmann_json::nlohmann_json
    spdlog::spdlog
    CLI11::CLI11
)

if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weather_analytics PRIVATE -Wall -Wextra -Wpedantic)
endif()
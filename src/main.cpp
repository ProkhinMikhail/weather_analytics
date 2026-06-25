#include "config/Config.h"
#include "db/Database.h"
#include "db/Repository.h"
#include "cli/CommandHandler.h"

#include <CLI/CLI.hpp>
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

int main(int argc, char** argv) {

    #ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
    #endif

    CLI::App app{"Weather Analytics -- информационно-аналитическая система погодных данных"};
    app.require_subcommand(1);

    weather::cli::LoadArgs loadArgs;
    auto* loadCmd = app.add_subcommand("load", "Загрузить исторические данные за период");
    loadCmd->add_option("--city", loadArgs.city, "Город")->required();
    loadCmd->add_option("--lat", loadArgs.latitude, "Широта (нужна при создании новой станции)");
    loadCmd->add_option("--lon", loadArgs.longitude, "Долгота (нужна при создании новой станции)");
    loadCmd->add_option("--country", loadArgs.country, "Страна (нужна при создании новой станции)");
    loadCmd->add_option("--from", loadArgs.fromDate, "Дата начала, YYYY-MM-DD")->required();
    loadCmd->add_option("--to", loadArgs.toDate, "Дата конца, YYYY-MM-DD")->required();

    weather::cli::AggregateArgs aggregateArgs;
    auto* aggregateCmd = app.add_subcommand("aggregate", "Посчитать агрегаты по периодам");
    aggregateCmd->add_option("--city", aggregateArgs.city, "Город")->required();
    aggregateCmd->add_option("--from", aggregateArgs.fromDate, "Дата начала, YYYY-MM-DD")->required();
    aggregateCmd->add_option("--to", aggregateArgs.toDate, "Дата конца, YYYY-MM-DD")->required();
    aggregateCmd->add_option("--period", aggregateArgs.period, "day|month|year")
        ->default_val("month");

    weather::cli::AnomalyArgs anomalyArgs;
    auto* anomalyCmd = app.add_subcommand("detect-anomalies", "Найти аномалии в данных");
    anomalyCmd->add_option("--city", anomalyArgs.city, "Город")->required();
    anomalyCmd->add_option("--from", anomalyArgs.fromDate, "Дата начала, YYYY-MM-DD")->required();
    anomalyCmd->add_option("--to", anomalyArgs.toDate, "Дата конца, YYYY-MM-DD")->required();

    weather::cli::ForecastArgs forecastArgs;
    auto* forecastCmd = app.add_subcommand("forecast", "Построить прогноз температуры");
    forecastCmd->add_option("--city", forecastArgs.city, "Город")->required();
    forecastCmd->add_option("--from", forecastArgs.fromDate, "Дата начала истории, YYYY-MM-DD")->required();
    forecastCmd->add_option("--to", forecastArgs.toDate, "Дата конца истории, YYYY-MM-DD")->required();
    forecastCmd->add_option("--model", forecastArgs.model,
        "moving_average|exponential_smoothing|linear_regression")
        ->default_val("linear_regression");
    forecastCmd->add_option("--horizon", forecastArgs.horizonDays, "Горизонт прогноза в днях")
        ->default_val(7);
    forecastCmd->add_option("--metric", forecastArgs.metric,
        "temperature|humidity|pressure|wind_speed|precipitation")
        ->default_val("temperature");

    weather::cli::CompareArgs compareArgs;
    auto* compareCmd = app.add_subcommand("compare", "Сравнить погодные условия по городам");
    compareCmd->add_option("--cities", compareArgs.cities, "Города через запятую")
        ->required()->delimiter(',');
    compareCmd->add_option("--from", compareArgs.fromDate, "Дата начала, YYYY-MM-DD")->required();
    compareCmd->add_option("--to", compareArgs.toDate, "Дата конца, YYYY-MM-DD")->required();

    weather::cli::ReportArgs reportArgs;
    auto* reportCmd = app.add_subcommand("report", "Сформировать итоговый PDF-отчёт");
    reportCmd->add_option("--city", reportArgs.city, "Город")->required();
    reportCmd->add_option("--from", reportArgs.fromDate, "Дата начала, YYYY-MM-DD")->required();
    reportCmd->add_option("--to", reportArgs.toDate, "Дата конца, YYYY-MM-DD")->required();
    reportCmd->add_option("--forecast-model", reportArgs.forecastModel,
        "moving_average|exponential_smoothing|linear_regression")
        ->default_val("linear_regression");
    reportCmd->add_option("--horizon", reportArgs.forecastHorizonDays, "Горизонт прогноза в днях")
        ->default_val(7);
    reportCmd->add_option("--output", reportArgs.outputPath, "Путь для сохранения PDF");
    reportCmd->add_option("--forecast-metric", reportArgs.forecastMetric,
        "temperature|humidity|pressure|wind_speed|precipitation")
        ->default_val("temperature");

    auto* listCmd = app.add_subcommand("list-stations", "Показать список станций в базе");

    CLI11_PARSE(app, argc, argv);

    try {
        weather::config::Config config = weather::config::Config::load(".env");

        weather::db::Database database(config.connectionString());
        weather::db::Repository repository(database);
        weather::cli::CommandHandler handler(config, database, repository);

        if (loadCmd->parsed())      return handler.handleLoad(loadArgs);
        if (aggregateCmd->parsed()) return handler.handleAggregate(aggregateArgs);
        if (anomalyCmd->parsed())   return handler.handleDetectAnomalies(anomalyArgs);
        if (forecastCmd->parsed())  return handler.handleForecast(forecastArgs);
        if (compareCmd->parsed())   return handler.handleCompare(compareArgs);
        if (reportCmd->parsed())    return handler.handleReport(reportArgs);
        if (listCmd->parsed())      return handler.handleListStations();

    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
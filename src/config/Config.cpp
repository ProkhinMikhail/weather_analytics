#include "config/Config.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <cstdlib>
#include <algorithm>

namespace weather::config {

namespace {

std::string trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    size_t end = s.find_last_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    return s.substr(start, end - start + 1);
}

std::unordered_map<std::string, std::string> parseEnvFile(const std::string& path) {
    std::unordered_map<std::string, std::string> result;
    std::ifstream file(path);
    if (!file.is_open()) {
        return result;
    }

    std::string line;
    while (std::getline(file, line)) {
        std::string trimmed = trim(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;

        auto eqPos = trimmed.find('=');
        if (eqPos == std::string::npos) continue;

        std::string key = trim(trimmed.substr(0, eqPos));
        std::string value = trim(trimmed.substr(eqPos + 1));

        if (!value.empty() && (value.front() == '"' || value.front() == '\'')) {
            if (value.size() >= 2 && value.back() == value.front()) {
                value = value.substr(1, value.size() - 2);
            }
        }

        result[key] = value;
    }
    return result;
}

std::string getEnvOrDefault(
    const std::unordered_map<std::string, std::string>& fileVars,
    const std::string& key,
    const std::string& defaultValue = "")
{
    // Приоритет: переменная окружения системы > значение из .env > дефолт
    if (const char* sysVal = std::getenv(key.c_str())) {
        return std::string(sysVal);
    }
    auto it = fileVars.find(key);
    if (it != fileVars.end()) {
        return it->second;
    }
    return defaultValue;
}

std::string requireEnv(
    const std::unordered_map<std::string, std::string>& fileVars,
    const std::string& key)
{
    std::string value = getEnvOrDefault(fileVars, key);
    if (value.empty()) {
        throw std::runtime_error("Missing required config value: " + key);
    }
    return value;
}

}

Config Config::load(const std::string& envFilePath) {
    auto fileVars = parseEnvFile(envFilePath);

    Config cfg;

    cfg.dbHost_     = requireEnv(fileVars, "DB_HOST");
    cfg.dbName_     = requireEnv(fileVars, "DB_NAME");
    cfg.dbUser_     = requireEnv(fileVars, "DB_USER");
    cfg.dbPassword_ = requireEnv(fileVars, "DB_PASSWORD");

    std::string portStr = getEnvOrDefault(fileVars, "DB_PORT", "5432");
    cfg.dbPort_ = std::stoi(portStr);

    cfg.openMeteoBaseUrl_ = getEnvOrDefault(
        fileVars, "OPEN_METEO_BASE_URL",
        "https://archive-api.open-meteo.com/v1/archive");
    cfg.noaaBaseUrl_ = getEnvOrDefault(
        fileVars, "NOAA_BASE_URL",
        "https://www.ncdc.noaa.gov/cdo-web/api/v2");
    cfg.noaaApiToken_ = getEnvOrDefault(fileVars, "NOAA_API_TOKEN");

    cfg.logLevel_ = getEnvOrDefault(fileVars, "LOG_LEVEL", "info");
    cfg.logFile_  = getEnvOrDefault(fileVars, "LOG_FILE", "logs/weather_analytics.log");

    cfg.dataExportsDir_ = getEnvOrDefault(fileVars, "DATA_EXPORTS_DIR", "reports/data_exports");
    cfg.chartsDir_      = getEnvOrDefault(fileVars, "CHARTS_DIR", "reports/charts");
    cfg.pdfOutputDir_   = getEnvOrDefault(fileVars, "PDF_OUTPUT_DIR", "reports/pdf");

    cfg.pythonExecutable_ = getEnvOrDefault(fileVars, "PYTHON_EXECUTABLE", "python");
    cfg.reportScriptPath_ = getEnvOrDefault(fileVars, "REPORT_SCRIPT_PATH", "scripts/build_report.py");

    return cfg;
}

std::string Config::connectionString() const {
    std::ostringstream oss;
    oss << "host=" << dbHost_
        << " port=" << dbPort_
        << " dbname=" << dbName_
        << " user=" << dbUser_
        << " password=" << dbPassword_;
    return oss.str();
}

}
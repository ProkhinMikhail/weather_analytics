#pragma once

#include <string>

namespace weather::config {

class Config {
public:
    static Config load(const std::string& envFilePath = ".env");

    const std::string& dbHost() const { return dbHost_; }
    int dbPort() const { return dbPort_; }
    const std::string& dbName() const { return dbName_; }
    const std::string& dbUser() const { return dbUser_; }
    const std::string& dbPassword() const { return dbPassword_; }

    std::string connectionString() const;

    const std::string& openMeteoBaseUrl() const { return openMeteoBaseUrl_; }
    const std::string& noaaBaseUrl() const { return noaaBaseUrl_; }
    const std::string& noaaApiToken() const { return noaaApiToken_; }

    const std::string& logLevel() const { return logLevel_; }
    const std::string& logFile() const { return logFile_; }

    const std::string& dataExportsDir() const { return dataExportsDir_; }
    const std::string& chartsDir() const { return chartsDir_; }
    const std::string& pdfOutputDir() const { return pdfOutputDir_; }

    const std::string& pythonExecutable() const { return pythonExecutable_; }
    const std::string& reportScriptPath() const { return reportScriptPath_; }

private:
    Config() = default;

    std::string dbHost_;
    int dbPort_ = 5432;
    std::string dbName_;
    std::string dbUser_;
    std::string dbPassword_;

    std::string openMeteoBaseUrl_;
    std::string noaaBaseUrl_;
    std::string noaaApiToken_;

    std::string logLevel_;
    std::string logFile_;

    std::string dataExportsDir_;
    std::string chartsDir_;
    std::string pdfOutputDir_;

    std::string pythonExecutable_;
    std::string reportScriptPath_;
};

}
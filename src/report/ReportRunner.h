#pragma once

#include <string>
#include <vector>

namespace weather::report {

struct ReportRunResult {
    bool success = false;
    int exitCode = -1;
    std::string output;
};

class ReportRunner {
public:
    ReportRunner(std::string pythonExecutable, std::string scriptPath);

    ReportRunResult run(const std::string& manifestPath, const std::string& outputPdfPath);

private:
    std::string pythonExecutable_;
    std::string scriptPath_;
    
    static std::string quoteArg(const std::string& arg);
};

}
#include "report/ReportRunner.h"

#include <array>
#include <sstream>
#include <stdexcept>

#if defined(_WIN32)
    #define POPEN _popen
    #define PCLOSE _pclose
#else
    #define POPEN popen
    #define PCLOSE pclose
#endif

namespace weather::report {

ReportRunner::ReportRunner(std::string pythonExecutable, std::string scriptPath)
    : pythonExecutable_(std::move(pythonExecutable))
    , scriptPath_(std::move(scriptPath))
{}

std::string ReportRunner::quoteArg(const std::string& arg) {
    return "\"" + arg + "\"";
}

ReportRunResult ReportRunner::run(const std::string& manifestPath, const std::string& outputPdfPath) {
    std::ostringstream cmd;

#if defined(_WIN32)
    if (pythonExecutable_ == "python" || pythonExecutable_ == "python3") {
        cmd << pythonExecutable_ << " ";
    } else {
        cmd << quoteArg(pythonExecutable_) << " ";
    }
#else
    cmd << quoteArg(pythonExecutable_) << " ";
#endif

    cmd << quoteArg(scriptPath_) << " "
        << "--manifest " << quoteArg(manifestPath) << " "
        << "--output " << quoteArg(outputPdfPath);

    std::string fullCommand = cmd.str();

    ReportRunResult result;

    FILE* pipe = POPEN(fullCommand.c_str(), "r");
    if (!pipe) {
        result.success = false;
        result.output = "Failed to start process: " + fullCommand;
        return result;
    }

    std::array<char, 256> buffer;
    while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr) {
        result.output += buffer.data();
    }

    int rc = PCLOSE(pipe);
    result.exitCode = rc;
    result.success = (rc == 0);

    return result;
}

}
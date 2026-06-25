#pragma once

#include "etl/DataSource.h"
#include "etl/Validator.h"
#include "etl/Transformer.h"
#include "db/Repository.h"

#include <string>
#include <memory>

namespace weather::etl {

struct LoadResult {
    std::string runId;
    int totalFetched = 0;
    int totalRejected = 0;
    int totalInserted = 0;
    int totalSkippedAsDuplicate = 0;
    bool success = false;
    std::string errorMessage;
};

class Loader {
public:
    Loader(
        std::shared_ptr<DataSource> dataSource,
        db::Repository& repository,
        Validator validator = Validator{},
        Transformer transformer = Transformer{});

    LoadResult run(
        int stationId,
        double latitude,
        double longitude,
        const std::string& fromDate,
        const std::string& toDate);

private:
    std::shared_ptr<DataSource> dataSource_;
    db::Repository& repository_;
    Validator validator_;
    Transformer transformer_;

    std::string generateRunId() const;
};

}
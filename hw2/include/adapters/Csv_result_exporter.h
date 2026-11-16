#pragma once

#include "application/Ports.h"

class CsvResultExporter final : public IResultExporter {
public:
    void exportResults(const std::string &path, const std::vector<ResultLine> &lines) const override;
};

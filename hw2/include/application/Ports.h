#pragma once

#include <string>
#include <vector>

#include "domain/Gradebook.h"

class IGradebookRepository {
public:
    virtual ~IGradebookRepository() = default;

    virtual Gradebook load() const = 0;
    virtual void save(const Gradebook &gradebook) = 0;
};

struct ResultLine {
    std::string studentId;
    std::string studentName;
    double result = 0.0;
    std::string policy;
};

class IResultExporter {
public:
    virtual ~IResultExporter() = default;

    virtual void exportResults(const std::string &path, const std::vector<ResultLine> &lines) const = 0;
};

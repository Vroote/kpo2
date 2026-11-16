#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "application/Ports.h"
#include "domain/Result_service.h"

struct GroupAnalytics {
    std::size_t studentCount = 0;
    std::size_t evaluationCount = 0;
    std::optional<double> average;
    std::optional<double> minimum;
    std::optional<double> maximum;
};

class EvaluationFacade {
public:
    EvaluationFacade(IGradebookRepository &repository, const ResultService &results, const IResultExporter &exporter);

    void addStudent(std::string id, std::string name);
    void addCriterion(std::string id, std::string name, double maxScore, double weight);
    void evaluate(const std::string &studentId, const std::string &criterionId, double score);
    void cancelEvaluation(const std::string &studentId, const std::string &criterionId);

    std::vector<Student> students() const;
    std::vector<Criterion> criteria() const;
    std::vector<Evaluation> evaluations(const std::string &studentId) const;
    double result(const std::string &studentId, const IResultPolicy &policy) const;
    GroupAnalytics analytics(const IResultPolicy &policy) const;
    void exportResults(const std::string &path, const IResultPolicy &policy) const;

private:
    std::vector<ResultLine> resultLines(const Gradebook &gradebook, const IResultPolicy &policy) const;

    IGradebookRepository &repository_;
    const ResultService &results_;
    const IResultExporter &exporter_;
};

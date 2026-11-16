#include "application/Evaluation_facade.h"

#include <algorithm>
#include <utility>

EvaluationFacade::EvaluationFacade(IGradebookRepository &repository, const ResultService &results,
                                    const IResultExporter &exporter) :
    repository_(repository), results_(results), exporter_(exporter) {}

void EvaluationFacade::addStudent(std::string id, std::string name) {
    Student student(StudentId(std::move(id)), std::move(name));
    Gradebook gradebook = repository_.load();
    gradebook.addStudent(std::move(student));
    repository_.save(gradebook);
}

void EvaluationFacade::addCriterion(std::string id, std::string name, double maxScore, double weight) {
    Criterion criterion(CriterionId(std::move(id)), std::move(name), maxScore, weight);
    Gradebook gradebook = repository_.load();
    gradebook.addCriterion(std::move(criterion));
    repository_.save(gradebook);
}

void EvaluationFacade::evaluate(const std::string &studentId, const std::string &criterionId, double score) {
    Gradebook gradebook = repository_.load();
    gradebook.evaluate(StudentId(studentId), CriterionId(criterionId), score);
    repository_.save(gradebook);
}

void EvaluationFacade::cancelEvaluation(const std::string &studentId, const std::string &criterionId) {
    Gradebook gradebook = repository_.load();
    gradebook.cancelEvaluation(StudentId(studentId), CriterionId(criterionId));
    repository_.save(gradebook);
}

std::vector<Student> EvaluationFacade::students() const { return repository_.load().students(); }

std::vector<Criterion> EvaluationFacade::criteria() const { return repository_.load().criteria(); }

std::vector<Evaluation> EvaluationFacade::evaluations(const std::string &studentId) const {
    const Gradebook gradebook = repository_.load();
    const StudentId id(studentId);
    gradebook.student(id);
    std::vector<Evaluation> result;
    for (const Evaluation &evaluation: gradebook.evaluations()) {
        if (evaluation.studentId() == id) {
            result.push_back(evaluation);
        }
    }
    return result;
}

double EvaluationFacade::result(const std::string &studentId, const IResultPolicy &policy) const {
    return results_.calculate(repository_.load(), StudentId(studentId), policy);
}

std::vector<ResultLine> EvaluationFacade::resultLines(const Gradebook &gradebook, const IResultPolicy &policy) const {
    std::vector<ResultLine> lines;
    lines.reserve(gradebook.students().size());
    for (const Student &student: gradebook.students()) {
        lines.push_back({student.id().value(), student.name(), results_.calculate(gradebook, student.id(), policy),
                         std::string(policy.id())});
    }
    return lines;
}

GroupAnalytics EvaluationFacade::analytics(const IResultPolicy &policy) const {
    const Gradebook gradebook = repository_.load();
    GroupAnalytics analytics;
    analytics.studentCount = gradebook.students().size();
    analytics.evaluationCount = gradebook.evaluations().size();
    const std::vector<ResultLine> lines = resultLines(gradebook, policy);
    if (lines.empty()) {
        return analytics;
    }

    long double total = 0.0L;
    double minimum = ResultService::kResultScale;
    double maximum = 0.0;
    for (const ResultLine &line: lines) {
        total += line.result;
        minimum = std::min(minimum, line.result);
        maximum = std::max(maximum, line.result);
    }
    analytics.average = static_cast<double>(total / lines.size());
    analytics.minimum = minimum;
    analytics.maximum = maximum;
    return analytics;
}

void EvaluationFacade::exportResults(const std::string &path, const IResultPolicy &policy) const {
    const Gradebook gradebook = repository_.load();
    const std::vector<ResultLine> lines = resultLines(gradebook, policy);
    exporter_.exportResults(path, lines);
}

#include "domain/Model.h"

#include <cmath>
#include <stdexcept>
#include <utility>

#include "domain/Gradebook.h"

namespace {

    std::string requireText(std::string value, const char *message) {
        if (value.find_first_not_of(" \t\r\n") == std::string::npos) {
            throw std::invalid_argument(message);
        }
        return value;
    }

    double checkedMaxScore(double maxScore) {
        if (!std::isfinite(maxScore) || maxScore <= 0.0) {
            throw std::invalid_argument("Максимальный балл должен быть конечным числом больше нуля");
        }
        return maxScore;
    }

    double checkedWeight(double weight) {
        if (!std::isfinite(weight) || weight <= 0.0 || weight > 1.0) {
            throw std::invalid_argument("Вес должен быть конечным числом в диапазоне (0, 1]");
        }
        return weight;
    }

} // namespace

StudentId::StudentId(std::string value) :
    value_(requireText(std::move(value), "Идентификатор студента не может быть пустым")) {}

const std::string &StudentId::value() const { return value_; }

CriterionId::CriterionId(std::string value) :
    value_(requireText(std::move(value), "Идентификатор критерия не может быть пустым")) {}

const std::string &CriterionId::value() const { return value_; }

Student::Student(StudentId id, std::string name) :
    id_(std::move(id)), name_(requireText(std::move(name), "Имя студента не может быть пустым")) {}

const StudentId &Student::id() const { return id_; }

const std::string &Student::name() const { return name_; }

Criterion::Criterion(CriterionId id, std::string name, double maxScore, double weight) :
    id_(std::move(id)), name_(requireText(std::move(name), "Название критерия не может быть пустым")),
    maxScore_(checkedMaxScore(maxScore)), weight_(checkedWeight(weight)) {}

const CriterionId &Criterion::id() const { return id_; }

const std::string &Criterion::name() const { return name_; }

double Criterion::maxScore() const { return maxScore_; }

double Criterion::weight() const { return weight_; }

Evaluation::Evaluation(StudentId studentId, CriterionId criterionId, double score) :
    studentId_(std::move(studentId)), criterionId_(std::move(criterionId)), score_(score) {}

const StudentId &Evaluation::studentId() const { return studentId_; }

const CriterionId &Evaluation::criterionId() const { return criterionId_; }

double Evaluation::score() const { return score_; }

Evaluation EvaluationFactory::create(const Gradebook &gradebook, const StudentId &studentId,
                                     const CriterionId &criterionId, double score) {
    gradebook.student(studentId);
    const Criterion &criterion = gradebook.criterion(criterionId);
    if (!std::isfinite(score) || score < 0.0 || score > criterion.maxScore()) {
        throw std::invalid_argument("Балл должен быть конечным числом в диапазоне от 0 до максимального балла критерия");
    }
    return Evaluation(studentId, criterionId, score);
}

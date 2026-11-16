#include "domain/Gradebook.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

void Gradebook::addStudent(Student student) {
    const auto existing = std::ranges::find(students_, student.id(), &Student::id);
    if (existing != students_.end()) {
        throw std::invalid_argument("Студент с таким идентификатором уже существует");
    }
    students_.push_back(std::move(student));
}

void Gradebook::addCriterion(Criterion criterion) {
    const auto existing = std::ranges::find(criteria_, criterion.id(), &Criterion::id);
    if (existing != criteria_.end()) {
        throw std::invalid_argument("Критерий с таким идентификатором уже существует");
    }
    criteria_.push_back(std::move(criterion));
}

void Gradebook::evaluate(const StudentId &studentId, const CriterionId &criterionId, double score) {
    Evaluation value = EvaluationFactory::create(*this, studentId, criterionId, score);
    const auto existing = std::ranges::find_if(evaluations_, [&](const Evaluation &evaluation) {
        return evaluation.studentId() == studentId && evaluation.criterionId() == criterionId;
    });
    if (existing == evaluations_.end()) {
        evaluations_.push_back(std::move(value));
    } else {
        *existing = std::move(value);
    }
}

void Gradebook::cancelEvaluation(const StudentId &studentId, const CriterionId &criterionId) {
    student(studentId);
    criterion(criterionId);
    const auto existing = std::ranges::find_if(evaluations_, [&](const Evaluation &evaluation) {
        return evaluation.studentId() == studentId && evaluation.criterionId() == criterionId;
    });
    if (existing == evaluations_.end()) {
        throw std::invalid_argument("Оценка по этому критерию не выставлена");
    }
    evaluations_.erase(existing);
}

const std::vector<Student> &Gradebook::students() const { return students_; }

const std::vector<Criterion> &Gradebook::criteria() const { return criteria_; }

const std::vector<Evaluation> &Gradebook::evaluations() const { return evaluations_; }

const Student &Gradebook::student(const StudentId &id) const {
    const auto existing = std::ranges::find(students_, id, &Student::id);
    if (existing == students_.end()) {
        throw std::invalid_argument("Неизвестный студент: " + id.value());
    }
    return *existing;
}

const Criterion &Gradebook::criterion(const CriterionId &id) const {
    const auto existing = std::ranges::find(criteria_, id, &Criterion::id);
    if (existing == criteria_.end()) {
        throw std::invalid_argument("Неизвестный критерий: " + id.value());
    }
    return *existing;
}

const Evaluation *Gradebook::evaluation(const StudentId &studentId, const CriterionId &criterionId) const {
    student(studentId);
    criterion(criterionId);
    const auto existing = std::ranges::find_if(evaluations_, [&](const Evaluation &evaluation) {
        return evaluation.studentId() == studentId && evaluation.criterionId() == criterionId;
    });
    return existing == evaluations_.end() ? nullptr : &*existing;
}

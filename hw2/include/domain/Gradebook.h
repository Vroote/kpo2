#pragma once

#include <vector>

#include "domain/Model.h"

class Gradebook {
public:
    void addStudent(Student student);
    void addCriterion(Criterion criterion);
    void evaluate(const StudentId &studentId, const CriterionId &criterionId, double score);
    void cancelEvaluation(const StudentId &studentId, const CriterionId &criterionId);

    const std::vector<Student> &students() const;
    const std::vector<Criterion> &criteria() const;
    const std::vector<Evaluation> &evaluations() const;

    const Student &student(const StudentId &id) const;
    const Criterion &criterion(const CriterionId &id) const;
    const Evaluation *evaluation(const StudentId &studentId, const CriterionId &criterionId) const;

private:
    std::vector<Student> students_;
    std::vector<Criterion> criteria_;
    std::vector<Evaluation> evaluations_;
};

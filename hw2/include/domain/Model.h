#pragma once

#include <string>

class StudentId {
public:
    explicit StudentId(std::string value);

    const std::string &value() const;
    bool operator==(const StudentId &) const = default;

private:
    std::string value_;
};

class CriterionId {
public:
    explicit CriterionId(std::string value);

    const std::string &value() const;
    bool operator==(const CriterionId &) const = default;

private:
    std::string value_;
};

class Student {
public:
    Student(StudentId id, std::string name);

    const StudentId &id() const;
    const std::string &name() const;

private:
    StudentId id_;
    std::string name_;
};

class Criterion {
public:
    Criterion(CriterionId id, std::string name, double maxScore, double weight);

    const CriterionId &id() const;
    const std::string &name() const;
    double maxScore() const;
    double weight() const;

private:
    CriterionId id_;
    std::string name_;
    double maxScore_;
    double weight_;
};

class Gradebook;
class EvaluationFactory;

class Evaluation {
public:
    const StudentId &studentId() const;
    const CriterionId &criterionId() const;
    double score() const;

private:
    friend class EvaluationFactory;

    Evaluation(StudentId studentId, CriterionId criterionId, double score);

    StudentId studentId_;
    CriterionId criterionId_;
    double score_;
};

class EvaluationFactory {
public:
    static Evaluation create(const Gradebook &gradebook, const StudentId &studentId,
                             const CriterionId &criterionId, double score);
};

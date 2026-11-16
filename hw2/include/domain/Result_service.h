#pragma once

#include <string_view>

#include "domain/Gradebook.h"

class IResultPolicy {
public:
    virtual ~IResultPolicy() = default;

    virtual std::string_view id() const = 0;
    virtual double normalizedScore(const Criterion &criterion, const Evaluation *evaluation) const = 0;
};

class MissingAsZero final : public IResultPolicy {
public:
    std::string_view id() const override;
    double normalizedScore(const Criterion &criterion, const Evaluation *evaluation) const override;
};

class RequireComplete final : public IResultPolicy {
public:
    std::string_view id() const override;
    double normalizedScore(const Criterion &criterion, const Evaluation *evaluation) const override;
};

class ResultService {
public:
    static constexpr double kResultScale = 10.0;

    double calculate(const Gradebook &gradebook, const StudentId &studentId, const IResultPolicy &policy) const;
};

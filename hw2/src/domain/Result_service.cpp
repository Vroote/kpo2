#include "domain/Result_service.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

std::string_view MissingAsZero::id() const { return "zero"; }

double MissingAsZero::normalizedScore(const Criterion &criterion, const Evaluation *evaluation) const {
    return evaluation == nullptr ? 0.0 : evaluation->score() / criterion.maxScore();
}

std::string_view RequireComplete::id() const { return "strict"; }

double RequireComplete::normalizedScore(const Criterion &criterion, const Evaluation *evaluation) const {
    if (evaluation == nullptr) {
        throw std::invalid_argument("Не выставлена оценка по критерию: " + criterion.id().value());
    }
    return evaluation->score() / criterion.maxScore();
}

double ResultService::calculate(const Gradebook &gradebook, const StudentId &studentId,
                                const IResultPolicy &policy) const {
    gradebook.student(studentId);
    if (gradebook.criteria().empty()) {
        throw std::invalid_argument("Нельзя рассчитать итог: рубрикатор пуст");
    }

    double maxWeight = 0.0;
    for (const Criterion &criterion: gradebook.criteria()) {
        maxWeight = std::max(maxWeight, criterion.weight());
    }

    long double weightedScore = 0.0L;
    long double totalWeight = 0.0L;
    for (const Criterion &criterion: gradebook.criteria()) {
        const Evaluation *evaluation = gradebook.evaluation(studentId, criterion.id());
        const double normalized = policy.normalizedScore(criterion, evaluation);
        if (!std::isfinite(normalized) || normalized < 0.0 || normalized > 1.0) {
            throw std::invalid_argument("Правило расчёта вернуло значение вне диапазона [0, 1]");
        }
        // Сначала делим score на maxScore: допустимый maxScore может быть близок к DBL_MAX.
        // Масштабирование сохраняет отношение весов даже для двух denorm_min.
        const long double weight = static_cast<long double>(criterion.weight()) / maxWeight;
        weightedScore += weight * normalized;
        totalWeight += weight;
    }
    const double result = static_cast<double>(weightedScore / totalWeight * kResultScale);
    return std::clamp(result, 0.0, kResultScale);
}

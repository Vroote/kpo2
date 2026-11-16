#include <limits>
#include <stdexcept>

#include <gtest/gtest.h>

#include "domain/Result_service.h"

namespace {

    class ResultTest : public ::testing::Test {
    protected:
        void SetUp() override { gradebook_.addStudent(Student(id_, "Иван")); }

        Gradebook gradebook_;
        StudentId id_{"s1"};
        ResultService service_;
        MissingAsZero zero_;
        RequireComplete strict_;
    };

} // namespace

TEST(ResultPolicies, RS01_PolicyIds) {
    EXPECT_EQ(MissingAsZero().id(), "zero");
    EXPECT_EQ(RequireComplete().id(), "strict");
}

TEST_F(ResultTest, RS02_EmptyRubricAndUnknownStudentAreRejected) {
    EXPECT_THROW(service_.calculate(gradebook_, id_, zero_), std::invalid_argument);
    gradebook_.addCriterion(Criterion(CriterionId("c1"), "Работа", 10, 1));
    EXPECT_THROW(service_.calculate(gradebook_, StudentId("missing"), zero_), std::invalid_argument);
}

TEST_F(ResultTest, RS03_WeightedDifferentMaxima) {
    gradebook_.addCriterion(Criterion(CriterionId("c1"), "Работа", 20, 0.25));
    gradebook_.addCriterion(Criterion(CriterionId("c2"), "Экзамен", 100, 0.75));
    gradebook_.evaluate(id_, CriterionId("c1"), 20);
    gradebook_.evaluate(id_, CriterionId("c2"), 50);
    EXPECT_NEAR(service_.calculate(gradebook_, id_, zero_), 6.25, 1e-12);
    EXPECT_NEAR(service_.calculate(gradebook_, id_, strict_), 6.25, 1e-12);
}

TEST_F(ResultTest, RS04_WeightsDoNotNeedToSumToOne) {
    gradebook_.addCriterion(Criterion(CriterionId("c1"), "Работа", 20, 1));
    gradebook_.addCriterion(Criterion(CriterionId("c2"), "Экзамен", 100, 1));
    gradebook_.evaluate(id_, CriterionId("c1"), 20);
    gradebook_.evaluate(id_, CriterionId("c2"), 50);
    EXPECT_NEAR(service_.calculate(gradebook_, id_, zero_), 7.5, 1e-12);
}

TEST_F(ResultTest, RS05_MissingZeroKeepsAllWeightsInDenominator) {
    gradebook_.addCriterion(Criterion(CriterionId("c1"), "Работа", 10, 0.25));
    gradebook_.addCriterion(Criterion(CriterionId("c2"), "Экзамен", 10, 0.75));
    gradebook_.evaluate(id_, CriterionId("c1"), 10);
    EXPECT_NEAR(service_.calculate(gradebook_, id_, zero_), 2.5, 1e-12);
    EXPECT_THROW(service_.calculate(gradebook_, id_, strict_), std::invalid_argument);
}

TEST_F(ResultTest, RS06_StrictRequiresEveryCriterion) {
    gradebook_.addCriterion(Criterion(CriterionId("c1"), "Работа", 10, 0.5));
    gradebook_.addCriterion(Criterion(CriterionId("c2"), "Экзамен", 10, 0.5));
    gradebook_.evaluate(id_, CriterionId("c1"), 10);
    EXPECT_THROW(service_.calculate(gradebook_, id_, strict_), std::invalid_argument);
    gradebook_.evaluate(id_, CriterionId("c2"), 5);
    EXPECT_DOUBLE_EQ(service_.calculate(gradebook_, id_, strict_), 7.5);
}

TEST_F(ResultTest, RS07_RecalculationAfterCorrectionAndCancellation) {
    gradebook_.addCriterion(Criterion(CriterionId("c1"), "Работа", 10, 1));
    gradebook_.evaluate(id_, CriterionId("c1"), 4);
    EXPECT_DOUBLE_EQ(service_.calculate(gradebook_, id_, zero_), 4);
    gradebook_.evaluate(id_, CriterionId("c1"), 8);
    EXPECT_DOUBLE_EQ(service_.calculate(gradebook_, id_, zero_), 8);
    gradebook_.cancelEvaluation(id_, CriterionId("c1"));
    EXPECT_DOUBLE_EQ(service_.calculate(gradebook_, id_, zero_), 0);
}

TEST_F(ResultTest, RS08_MaximumDoubleDoesNotOverflowFormula) {
    const double maximum = std::numeric_limits<double>::max();
    gradebook_.addCriterion(Criterion(CriterionId("c1"), "Работа", maximum, 1));
    gradebook_.evaluate(id_, CriterionId("c1"), maximum);
    EXPECT_DOUBLE_EQ(service_.calculate(gradebook_, id_, strict_), 10);
    gradebook_.evaluate(id_, CriterionId("c1"), maximum / 2);
    EXPECT_DOUBLE_EQ(service_.calculate(gradebook_, id_, strict_), 5);
}

TEST_F(ResultTest, RS09_SubnormalEqualWeightsKeepTheirRelativeContribution) {
    const double weight = std::numeric_limits<double>::denorm_min();
    gradebook_.addCriterion(Criterion(CriterionId("c1"), "Работа", 10, weight));
    gradebook_.addCriterion(Criterion(CriterionId("c2"), "Экзамен", 10, weight));
    gradebook_.evaluate(id_, CriterionId("c1"), 5);
    gradebook_.evaluate(id_, CriterionId("c2"), 10);
    EXPECT_DOUBLE_EQ(service_.calculate(gradebook_, id_, strict_), 7.5);
}

TEST_F(ResultTest, RS10_NoIntermediateRounding) {
    gradebook_.addCriterion(Criterion(CriterionId("c1"), "Работа", 3, 1));
    gradebook_.evaluate(id_, CriterionId("c1"), 1);
    EXPECT_NEAR(service_.calculate(gradebook_, id_, strict_), 10.0 / 3.0, 1e-12);
}

TEST_F(ResultTest, RS11_BadCustomPolicyIsRejected) {
    class BadPolicy final : public IResultPolicy {
    public:
        explicit BadPolicy(double value) : value_(value) {}
        std::string_view id() const override { return "bad"; }
        double normalizedScore(const Criterion &, const Evaluation *) const override { return value_; }
    private:
        double value_;
    };
    gradebook_.addCriterion(Criterion(CriterionId("c1"), "Работа", 10, 1));
    for (double value: {-0.1, 1.1, std::numeric_limits<double>::quiet_NaN(),
                        std::numeric_limits<double>::infinity()}) {
        EXPECT_THROW(service_.calculate(gradebook_, id_, BadPolicy(value)), std::invalid_argument);
    }
}

TEST_F(ResultTest, RS12_AddedCriterionChangesCurrentResult) {
    gradebook_.addCriterion(Criterion(CriterionId("c1"), "Работа", 10, 1));
    gradebook_.evaluate(id_, CriterionId("c1"), 10);
    EXPECT_DOUBLE_EQ(service_.calculate(gradebook_, id_, strict_), 10);
    gradebook_.addCriterion(Criterion(CriterionId("c2"), "Экзамен", 10, 1));
    EXPECT_DOUBLE_EQ(service_.calculate(gradebook_, id_, zero_), 5);
    EXPECT_THROW(service_.calculate(gradebook_, id_, strict_), std::invalid_argument);
}

TEST_F(ResultTest, RS13_SmallestPositiveMaximumIsAccepted) {
    const double maximum = std::numeric_limits<double>::denorm_min();
    gradebook_.addCriterion(Criterion(CriterionId("c1"), "Работа", maximum, 1));
    gradebook_.evaluate(id_, CriterionId("c1"), maximum);
    EXPECT_DOUBLE_EQ(service_.calculate(gradebook_, id_, strict_), 10);
    gradebook_.evaluate(id_, CriterionId("c1"), 0);
    EXPECT_DOUBLE_EQ(service_.calculate(gradebook_, id_, strict_), 0);
}

TEST_F(ResultTest, RS14_NonUniformSmallWeightsAreNormalized) {
    const double weight = std::numeric_limits<double>::denorm_min();
    gradebook_.addCriterion(Criterion(CriterionId("c1"), "Работа", 10, weight));
    gradebook_.addCriterion(Criterion(CriterionId("c2"), "Экзамен", 10, weight * 2));
    gradebook_.evaluate(id_, CriterionId("c1"), 10);
    gradebook_.evaluate(id_, CriterionId("c2"), 0);
    EXPECT_NEAR(service_.calculate(gradebook_, id_, strict_), 10.0 / 3, 1e-12);
}

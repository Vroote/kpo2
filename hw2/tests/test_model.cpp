#include <limits>
#include <stdexcept>
#include <type_traits>

#include <gtest/gtest.h>

#include "domain/Gradebook.h"

namespace {

    constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
    constexpr double kInfinity = std::numeric_limits<double>::infinity();

    static_assert(!std::is_convertible_v<StudentId, CriterionId>);
    static_assert(!std::is_constructible_v<Evaluation, StudentId, CriterionId, double>);

} // namespace

TEST(Model, MD01_IdValueAndEquality) {
    EXPECT_EQ(StudentId("s1").value(), "s1");
    EXPECT_EQ(StudentId("s1"), StudentId("s1"));
    EXPECT_NE(StudentId("s1"), StudentId("s2"));
    EXPECT_EQ(CriterionId("c1").value(), "c1");
    EXPECT_EQ(CriterionId("c1"), CriterionId("c1"));
    EXPECT_NE(CriterionId("c1"), CriterionId("c2"));
}

TEST(Model, MD02_BlankIdsAreRejected) {
    for (const std::string value: {"", " ", "\t\r\n"}) {
        EXPECT_THROW(StudentId{value}, std::invalid_argument);
        EXPECT_THROW(CriterionId{value}, std::invalid_argument);
    }
}

TEST(Model, MD03_StudentKeepsIdentityAndName) {
    const Student student(StudentId("s1"), "Иван Петров");
    EXPECT_EQ(student.id(), StudentId("s1"));
    EXPECT_EQ(student.name(), "Иван Петров");
    EXPECT_THROW(Student(StudentId("s1"), " \t"), std::invalid_argument);
}

TEST(Model, MD04_CriterionKeepsIdentityAndValues) {
    const Criterion criterion(CriterionId("c1"), "Экзамен", 100, 0.6);
    EXPECT_EQ(criterion.id(), CriterionId("c1"));
    EXPECT_EQ(criterion.name(), "Экзамен");
    EXPECT_DOUBLE_EQ(criterion.maxScore(), 100);
    EXPECT_DOUBLE_EQ(criterion.weight(), 0.6);
    EXPECT_THROW(Criterion(CriterionId("c1"), "", 10, 1), std::invalid_argument);
}

TEST(Model, MD05_MaximumMustBeFiniteAndPositive) {
    for (double value: {0.0, -1.0, kNaN, kInfinity, -kInfinity}) {
        EXPECT_THROW(Criterion(CriterionId("c1"), "Работа", value, 1), std::invalid_argument);
    }
    EXPECT_NO_THROW(Criterion(CriterionId("c1"), "Работа", std::numeric_limits<double>::max(), 1));
}

TEST(Model, MD06_WeightMustBeFiniteInRange) {
    for (double value: {0.0, -1.0, 1.01, kNaN, kInfinity}) {
        EXPECT_THROW(Criterion(CriterionId("c1"), "Работа", 10, value), std::invalid_argument);
    }
    EXPECT_NO_THROW(Criterion(CriterionId("c1"), "Работа", 10, 1));
    EXPECT_NO_THROW(Criterion(CriterionId("c1"), "Работа", 10, std::numeric_limits<double>::denorm_min()));
}

TEST(Model, MD07_FactoryRequiresStudentAndCriterionInGradebook) {
    Gradebook gradebook;
    EXPECT_THROW(EvaluationFactory::create(gradebook, StudentId("s1"), CriterionId("c1"), 1),
                 std::invalid_argument);
    gradebook.addStudent(Student(StudentId("s1"), "Иван"));
    EXPECT_THROW(EvaluationFactory::create(gradebook, StudentId("s1"), CriterionId("c1"), 1),
                 std::invalid_argument);
    gradebook.addCriterion(Criterion(CriterionId("c1"), "Работа", 10, 1));
    const Evaluation value = EvaluationFactory::create(gradebook, StudentId("s1"), CriterionId("c1"), 7.5);
    EXPECT_EQ(value.studentId(), StudentId("s1"));
    EXPECT_EQ(value.criterionId(), CriterionId("c1"));
    EXPECT_DOUBLE_EQ(value.score(), 7.5);
    EXPECT_TRUE(gradebook.evaluations().empty());
}

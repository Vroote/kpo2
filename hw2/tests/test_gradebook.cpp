#include <limits>
#include <stdexcept>

#include <gtest/gtest.h>

#include "domain/Gradebook.h"

namespace {

    class GradebookTest : public ::testing::Test {
    protected:
        void SetUp() override {
            gradebook_.addStudent(Student(studentId_, "Иван"));
            gradebook_.addCriterion(Criterion(criterionId_, "Работа", 10, 1));
        }

        Gradebook gradebook_;
        StudentId studentId_{"s1"};
        CriterionId criterionId_{"c1"};
    };

} // namespace

TEST(Gradebook, GB01_NewAggregateIsEmpty) {
    const Gradebook gradebook;
    EXPECT_TRUE(gradebook.students().empty());
    EXPECT_TRUE(gradebook.criteria().empty());
    EXPECT_TRUE(gradebook.evaluations().empty());
}

TEST_F(GradebookTest, GB02_DuplicateStudentDoesNotChangeAggregate) {
    EXPECT_THROW(gradebook_.addStudent(Student(studentId_, "Другой")), std::invalid_argument);
    ASSERT_EQ(gradebook_.students().size(), 1u);
    EXPECT_EQ(gradebook_.student(studentId_).name(), "Иван");
}

TEST_F(GradebookTest, GB03_DuplicateCriterionDoesNotChangeAggregate) {
    EXPECT_THROW(gradebook_.addCriterion(Criterion(criterionId_, "Другой", 20, 0.5)), std::invalid_argument);
    ASSERT_EQ(gradebook_.criteria().size(), 1u);
    EXPECT_EQ(gradebook_.criterion(criterionId_).name(), "Работа");
    EXPECT_DOUBLE_EQ(gradebook_.criterion(criterionId_).maxScore(), 10);
}

TEST_F(GradebookTest, GB04_ScoreBoundsAreAccepted) {
    gradebook_.evaluate(studentId_, criterionId_, 0);
    EXPECT_DOUBLE_EQ(gradebook_.evaluation(studentId_, criterionId_)->score(), 0);
    gradebook_.evaluate(studentId_, criterionId_, 10);
    EXPECT_DOUBLE_EQ(gradebook_.evaluation(studentId_, criterionId_)->score(), 10);
    EXPECT_EQ(gradebook_.evaluations().size(), 1u);
}

TEST_F(GradebookTest, GB05_InvalidScoreDoesNotReplaceExistingEvaluation) {
    gradebook_.evaluate(studentId_, criterionId_, 7);
    for (double score: {-0.1, 10.1, std::numeric_limits<double>::quiet_NaN(),
                        std::numeric_limits<double>::infinity()}) {
        EXPECT_THROW(gradebook_.evaluate(studentId_, criterionId_, score), std::invalid_argument);
        EXPECT_DOUBLE_EQ(gradebook_.evaluation(studentId_, criterionId_)->score(), 7);
        EXPECT_EQ(gradebook_.evaluations().size(), 1u);
    }
}

TEST_F(GradebookTest, GB06_UnknownStudentOrCriterionIsRejected) {
    EXPECT_THROW(gradebook_.evaluate(StudentId("missing"), criterionId_, 1), std::invalid_argument);
    EXPECT_THROW(gradebook_.evaluate(studentId_, CriterionId("missing"), 1), std::invalid_argument);
    EXPECT_THROW(gradebook_.student(StudentId("missing")), std::invalid_argument);
    EXPECT_THROW(gradebook_.criterion(CriterionId("missing")), std::invalid_argument);
    EXPECT_TRUE(gradebook_.evaluations().empty());
}

TEST_F(GradebookTest, GB07_CorrectionKeepsOtherStudentEvaluation) {
    const StudentId second("s2");
    gradebook_.addStudent(Student(second, "Анна"));
    gradebook_.evaluate(studentId_, criterionId_, 4);
    gradebook_.evaluate(second, criterionId_, 9);
    gradebook_.evaluate(studentId_, criterionId_, 8);
    ASSERT_EQ(gradebook_.evaluations().size(), 2u);
    EXPECT_DOUBLE_EQ(gradebook_.evaluation(studentId_, criterionId_)->score(), 8);
    EXPECT_DOUBLE_EQ(gradebook_.evaluation(second, criterionId_)->score(), 9);
}

TEST_F(GradebookTest, GB08_CancelAndReevaluate) {
    EXPECT_EQ(gradebook_.evaluation(studentId_, criterionId_), nullptr);
    gradebook_.evaluate(studentId_, criterionId_, 7);
    gradebook_.cancelEvaluation(studentId_, criterionId_);
    EXPECT_TRUE(gradebook_.evaluations().empty());
    EXPECT_EQ(gradebook_.evaluation(studentId_, criterionId_), nullptr);
    gradebook_.evaluate(studentId_, criterionId_, 9);
    EXPECT_DOUBLE_EQ(gradebook_.evaluation(studentId_, criterionId_)->score(), 9);
}

TEST_F(GradebookTest, GB09_CancelMissingOrUnknownDoesNotChangeState) {
    EXPECT_THROW(gradebook_.cancelEvaluation(studentId_, criterionId_), std::invalid_argument);
    gradebook_.evaluate(studentId_, criterionId_, 7);
    EXPECT_THROW(gradebook_.cancelEvaluation(StudentId("missing"), criterionId_), std::invalid_argument);
    EXPECT_THROW(gradebook_.cancelEvaluation(studentId_, CriterionId("missing")), std::invalid_argument);
    EXPECT_EQ(gradebook_.evaluations().size(), 1u);
}

TEST_F(GradebookTest, GB10_ListsKeepInsertionOrder) {
    gradebook_.addStudent(Student(StudentId("s2"), "Анна"));
    gradebook_.addCriterion(Criterion(CriterionId("c2"), "Экзамен", 100, 0.5));
    EXPECT_EQ(gradebook_.students()[0].id(), studentId_);
    EXPECT_EQ(gradebook_.students()[1].id(), StudentId("s2"));
    EXPECT_EQ(gradebook_.criteria()[0].id(), criterionId_);
    EXPECT_EQ(gradebook_.criteria()[1].id(), CriterionId("c2"));
}

#include <stdexcept>

#include <gtest/gtest.h>

#include "adapters/In_memory_repository.h"
#include "application/Evaluation_facade.h"
#include "Test_support.h"

namespace {

    class CountingRepository final : public IGradebookRepository {
    public:
        Gradebook load() const override { return book; }
        void save(const Gradebook &value) override {
            ++saveCount;
            book = value;
        }

        Gradebook book;
        int saveCount = 0;
    };

    class FacadeTest : public ::testing::Test {
    protected:
        void populate() {
            facade_.addStudent("s1", "Иван");
            facade_.addCriterion("c1", "Работа", 20, 1);
        }

        CountingRepository repository_;
        RecordingExporter exporter_;
        ResultService service_;
        EvaluationFacade facade_{repository_, service_, exporter_};
        MissingAsZero zero_;
        RequireComplete strict_;
    };

} // namespace

TEST_F(FacadeTest, FA01_ScenariosUseSharedRepository) {
    populate();
    facade_.evaluate("s1", "c1", 15);
    EXPECT_EQ(repository_.saveCount, 3);
    ASSERT_EQ(facade_.students().size(), 1u);
    ASSERT_EQ(facade_.criteria().size(), 1u);
    ASSERT_EQ(facade_.evaluations("s1").size(), 1u);
    EXPECT_DOUBLE_EQ(facade_.result("s1", zero_), 7.5);
}

TEST_F(FacadeTest, FA02_DomainErrorDoesNotCallSave) {
    populate();
    facade_.evaluate("s1", "c1", 15);
    const int previous = repository_.saveCount;
    EXPECT_THROW(facade_.evaluate("s1", "c1", 21), std::invalid_argument);
    EXPECT_THROW(facade_.addStudent("s1", "Другой"), std::invalid_argument);
    EXPECT_THROW(facade_.addCriterion("c1", "Другой", 10, 1), std::invalid_argument);
    EXPECT_THROW(facade_.cancelEvaluation("unknown", "c1"), std::invalid_argument);
    EXPECT_EQ(repository_.saveCount, previous);
    EXPECT_DOUBLE_EQ(facade_.result("s1", zero_), 7.5);
}

TEST_F(FacadeTest, FA03_CorrectionAndCancellationChangeResult) {
    populate();
    facade_.evaluate("s1", "c1", 10);
    EXPECT_DOUBLE_EQ(facade_.result("s1", zero_), 5);
    facade_.evaluate("s1", "c1", 20);
    EXPECT_DOUBLE_EQ(facade_.result("s1", strict_), 10);
    facade_.cancelEvaluation("s1", "c1");
    EXPECT_DOUBLE_EQ(facade_.result("s1", zero_), 0);
    EXPECT_THROW(facade_.result("s1", strict_), std::invalid_argument);
}

TEST_F(FacadeTest, FA04_EvaluationsAreFilteredByStudent) {
    populate();
    facade_.addStudent("s2", "Анна");
    facade_.evaluate("s1", "c1", 10);
    facade_.evaluate("s2", "c1", 20);
    ASSERT_EQ(facade_.evaluations("s1").size(), 1u);
    EXPECT_DOUBLE_EQ(facade_.evaluations("s1")[0].score(), 10);
    EXPECT_THROW(facade_.evaluations("unknown"), std::invalid_argument);
}

TEST_F(FacadeTest, FA05_AnalyticsOfEmptyGroup) {
    const GroupAnalytics value = facade_.analytics(strict_);
    EXPECT_EQ(value.studentCount, 0u);
    EXPECT_EQ(value.evaluationCount, 0u);
    EXPECT_FALSE(value.average.has_value());
    EXPECT_FALSE(value.minimum.has_value());
    EXPECT_FALSE(value.maximum.has_value());
}

TEST_F(FacadeTest, FA06_AnalyticsUsesSameSelectedPolicyForAllStudents) {
    populate();
    facade_.addStudent("s2", "Анна");
    facade_.evaluate("s1", "c1", 20);
    const GroupAnalytics value = facade_.analytics(zero_);
    EXPECT_EQ(value.studentCount, 2u);
    EXPECT_EQ(value.evaluationCount, 1u);
    EXPECT_DOUBLE_EQ(value.average.value(), 5);
    EXPECT_DOUBLE_EQ(value.minimum.value(), 0);
    EXPECT_DOUBLE_EQ(value.maximum.value(), 10);
    EXPECT_THROW(facade_.analytics(strict_), std::invalid_argument);
}

TEST_F(FacadeTest, FA07_ExportPassesCalculatedRowsToPort) {
    populate();
    facade_.evaluate("s1", "c1", 15);
    facade_.exportResults("chosen.csv", strict_);
    EXPECT_EQ(exporter_.calls, 1);
    EXPECT_EQ(exporter_.lastPath, "chosen.csv");
    ASSERT_EQ(exporter_.lastLines.size(), 1u);
    EXPECT_EQ(exporter_.lastLines[0].studentId, "s1");
    EXPECT_EQ(exporter_.lastLines[0].studentName, "Иван");
    EXPECT_DOUBLE_EQ(exporter_.lastLines[0].result, 7.5);
    EXPECT_EQ(exporter_.lastLines[0].policy, "strict");
}

TEST_F(FacadeTest, FA08_FailedStrictCalculationDoesNotCallExporter) {
    populate();
    facade_.addStudent("s2", "Анна");
    facade_.evaluate("s1", "c1", 15);
    EXPECT_THROW(facade_.exportResults("chosen.csv", strict_), std::invalid_argument);
    EXPECT_EQ(exporter_.calls, 0);
}

TEST_F(FacadeTest, FA09_EmptyGroupExportsNoRows) {
    facade_.exportResults("chosen.csv", zero_);
    EXPECT_EQ(exporter_.calls, 1);
    EXPECT_TRUE(exporter_.lastLines.empty());
}

TEST(Repository, RE01_LoadAndSaveAreIndependentSnapshots) {
    InMemoryGradebookRepository repository;
    Gradebook first = repository.load();
    first.addStudent(Student(StudentId("s1"), "Иван"));
    EXPECT_TRUE(repository.load().students().empty());
    repository.save(first);
    first.addStudent(Student(StudentId("s2"), "Анна"));
    EXPECT_EQ(repository.load().students().size(), 1u);
    Gradebook second = repository.load();
    second.addStudent(Student(StudentId("s3"), "Пётр"));
    EXPECT_EQ(repository.load().students().size(), 1u);
}

#include <sstream>
#include <stdexcept>

#include <gtest/gtest.h>

#include "adapters/Console_app.h"
#include "adapters/In_memory_repository.h"
#include "Test_support.h"

namespace {

    class ConsoleTest : public ::testing::Test {
    protected:
        std::string run(const std::string &input) {
            std::istringstream in(input);
            std::ostringstream out;
            ConsoleApp app(facade_, in, out);
            app.run();
            return out.str();
        }

        InMemoryGradebookRepository repository_;
        ResultService service_;
        RecordingExporter exporter_;
        EvaluationFacade facade_{repository_, service_, exporter_};
    };

} // namespace

TEST_F(ConsoleTest, CO01_ImmediateExitAndEmptyInput) {
    EXPECT_NE(run("0\n").find("0 - выход"), std::string::npos);
    EXPECT_EQ(run("").find("Ошибка"), std::string::npos);
    EXPECT_TRUE(facade_.students().empty());
}

TEST_F(ConsoleTest, CO02_EndToEndWithExplicitPolicyAndExport) {
    const std::string out = run("1\ns1\nИван\n2\nc1\nРабота\n20\n0.25\n"
                                "2\nc2\nЭкзамен\n100\n0.75\n"
                                "3\ns1\nc1\n20\n3\ns1\nc2\n50\n"
                                "5\n6\n7\ns1\n8\ns1\nstrict\n9\nzero\n"
                                "10\nchosen.csv\nstrict\n0\n");
    EXPECT_EQ(out.find("Ошибка"), std::string::npos) << out;
    EXPECT_NE(out.find("Итог: s1 = 6.25 / 10 (strict)"), std::string::npos);
    EXPECT_NE(out.find("Студентов: 1, оценок: 2"), std::string::npos);
    EXPECT_NE(out.find("s1 | Иван"), std::string::npos);
    EXPECT_NE(out.find("c1 | Работа | максимум 20 | вес 0.25"), std::string::npos);
    EXPECT_EQ(exporter_.calls, 1);
    ASSERT_EQ(exporter_.lastLines.size(), 1u);
    EXPECT_DOUBLE_EQ(exporter_.lastLines[0].result, 6.25);
}

TEST_F(ConsoleTest, CO03_CorrectionAndCancellationThroughMenu) {
    const std::string out = run("1\ns1\nИван\n2\nc1\nРабота\n10\n1\n"
                                "3\ns1\nc1\n4\n3\ns1\nc1\n8\n8\ns1\nzero\n"
                                "4\ns1\nc1\n8\ns1\nzero\n0\n");
    EXPECT_NE(out.find("Итог: s1 = 8 / 10"), std::string::npos);
    EXPECT_NE(out.find("Итог: s1 = 0 / 10"), std::string::npos);
    EXPECT_TRUE(facade_.evaluations("s1").empty());
}

TEST_F(ConsoleTest, CO04_BadNumberAndUnknownPolicyDoNotStopMenu) {
    const std::string out = run("2\nc1\nРабота\n10abc\n"
                                "1\ns1\nИван\n2\nc1\nРабота\n10\n1\n"
                                "8\ns1\nunknown\n8\ns1\nzero\n0\n");
    EXPECT_NE(out.find("Ожидалось число: «10abc»"), std::string::npos);
    EXPECT_NE(out.find("Неизвестное правило расчёта: unknown"), std::string::npos);
    EXPECT_NE(out.find("Итог: s1 = 0 / 10"), std::string::npos);
}

TEST_F(ConsoleTest, CO05_NonFiniteAndOutOfRangeDataAreRejected) {
    const std::string out = run("1\ns1\nИван\n2\nc1\nРабота\nnan\n1\n"
                                "2\nc1\nРабота\n10\n1\n3\ns1\nc1\n12\n"
                                "3\ns1\nc1\ninf\n0\n");
    EXPECT_NE(out.find("Ошибка:"), std::string::npos);
    EXPECT_TRUE(facade_.evaluations("s1").empty());
}

TEST_F(ConsoleTest, CO06_EofInsideMutatingCommandsKeepsState) {
    run("1\ns1\n");
    EXPECT_TRUE(facade_.students().empty());
    run("2\nc1\nРабота\n10\n");
    EXPECT_TRUE(facade_.criteria().empty());
    facade_.addStudent("s1", "Иван");
    facade_.addCriterion("c1", "Работа", 10, 1);
    run("3\ns1\nc1\n");
    EXPECT_TRUE(facade_.evaluations("s1").empty());
    facade_.evaluate("s1", "c1", 8);
    run("4\ns1\n");
    EXPECT_EQ(facade_.evaluations("s1").size(), 1u);
    run("10\nchosen.csv\n");
    EXPECT_EQ(exporter_.calls, 0);
}

TEST_F(ConsoleTest, CO07_TrimAndLastLineWithoutNewline) {
    const std::string out = run(" 1 \n s1 \n Иван \n5");
    EXPECT_NE(out.find("s1 | Иван"), std::string::npos);
}

TEST_F(ConsoleTest, CO08_UnknownMenuAndEmptyReports) {
    const std::string out = run("unknown\n5\n6\n9\nzero\n0\n");
    EXPECT_NE(out.find("Неизвестный пункт меню"), std::string::npos);
    EXPECT_NE(out.find("Студентов нет."), std::string::npos);
    EXPECT_NE(out.find("Рубрикатор пуст."), std::string::npos);
    EXPECT_NE(out.find("Студентов: 0, оценок: 0"), std::string::npos);
}

TEST(ConsoleErrors, CO09_ExporterRuntimeErrorIsPrintedAndLoopContinues) {
    class FailingExporter final : public IResultExporter {
    public:
        void exportResults(const std::string &, const std::vector<ResultLine> &) const override {
            throw std::runtime_error("Не удалось записать CSV");
        }
    } exporter;
    InMemoryGradebookRepository repository;
    ResultService service;
    EvaluationFacade facade(repository, service, exporter);
    std::istringstream in("10\nchosen.csv\nzero\n5\n0\n");
    std::ostringstream out;
    ConsoleApp(facade, in, out).run();
    EXPECT_NE(out.str().find("Ошибка: Не удалось записать CSV"), std::string::npos);
    EXPECT_NE(out.str().find("Студентов нет."), std::string::npos);
}

TEST_F(ConsoleTest, CO10_SmallPositiveInputValuesAreNotDisplayedAsZero) {
    const std::string out = run("1\ns1\nИван\n2\nc1\nМалый\n0.003\n0.001\n"
                                "3\ns1\nc1\n0.001\n6\n7\ns1\n8\ns1\nzero\n0\n");
    EXPECT_NE(out.find("c1 | Малый | максимум 0.003 | вес 0.001"), std::string::npos) << out;
    EXPECT_NE(out.find("Оценка сохранена: s1, c1, 0.001"), std::string::npos) << out;
    EXPECT_NE(out.find("c1 | 0.001"), std::string::npos) << out;
    EXPECT_NE(out.find("Итог: s1 = 3.33 / 10"), std::string::npos) << out;
}

#include <sstream>
#include <utility>

#include <gtest/gtest.h>

#include "Di_container.h"

TEST(DiContainer, DI01_SharedDependenciesWithinContainer) {
    std::istringstream in;
    std::ostringstream out;
    auto injector = makeInjector(in, out);
    EXPECT_EQ(&injector.create<IGradebookRepository &>(), &injector.create<IGradebookRepository &>());
    EXPECT_EQ(&injector.create<EvaluationFacade &>(), &injector.create<EvaluationFacade &>());
    EXPECT_EQ(&injector.create<std::istream &>(), &in);
    EXPECT_EQ(&injector.create<std::ostream &>(), &out);
}

TEST(DiContainer, DI02_AppAndFacadeShareRepository) {
    std::istringstream in("1\ns1\nИван\n5\n0\n");
    std::ostringstream out;
    auto injector = makeInjector(in, out);
    injector.create<ConsoleApp>().run();
    ASSERT_EQ(injector.create<EvaluationFacade &>().students().size(), 1u);
    EXPECT_EQ(injector.create<IGradebookRepository &>().load().students()[0].id(), StudentId("s1"));
    EXPECT_NE(out.str().find("s1 | Иван"), std::string::npos);
}

TEST(DiContainer, DI03_TwoContainersOwnDifferentGradebooks) {
    std::istringstream in;
    std::ostringstream out;
    auto first = makeInjector(in, out);
    first.create<EvaluationFacade &>().addStudent("isolation-first", "Первый");
    auto second = makeInjector(in, out);
    EXPECT_TRUE(second.create<EvaluationFacade &>().students().empty());
    EXPECT_NE(&first.create<IGradebookRepository &>(), &second.create<IGradebookRepository &>());
    second.create<EvaluationFacade &>().addStudent("isolation-second", "Второй");
    EXPECT_EQ(first.create<EvaluationFacade &>().students().size(), 1u);
    EXPECT_EQ(second.create<EvaluationFacade &>().students().size(), 1u);
}

TEST(DiContainer, DI04_ReturnedAndMovedInjectorKeepsDependenciesAlive) {
    std::istringstream in;
    std::ostringstream out;
    auto original = makeInjector(in, out);
    original.create<EvaluationFacade &>().addStudent("moved", "Иван");
    auto injector = std::move(original);
    EXPECT_EQ(injector.create<EvaluationFacade &>().students()[0].id(), StudentId("moved"));
    injector.create<EvaluationFacade &>().addCriterion("c1", "Работа", 10, 1);
    injector.create<EvaluationFacade &>().evaluate("moved", "c1", 8);
    EXPECT_DOUBLE_EQ(injector.create<EvaluationFacade &>().result("moved", MissingAsZero()), 8);
}

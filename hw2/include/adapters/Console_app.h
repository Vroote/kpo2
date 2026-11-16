#pragma once

#include <iosfwd>
#include <string>
#include <string_view>

#include "application/Evaluation_facade.h"

class ConsoleApp {
public:
    ConsoleApp(EvaluationFacade &facade, std::istream &in, std::ostream &out);

    void run();

private:
    void printMenu();
    void addStudent();
    void addCriterion();
    void evaluate();
    void cancelEvaluation();
    void students();
    void criteria();
    void evaluations();
    void result();
    void analytics();
    void exportResults();

    std::string readLine(std::string_view prompt);
    double readDouble(std::string_view prompt);
    const IResultPolicy &readPolicy();

    EvaluationFacade &facade_;
    std::istream &in_;
    std::ostream &out_;
    MissingAsZero missingAsZero_;
    RequireComplete requireComplete_;
};

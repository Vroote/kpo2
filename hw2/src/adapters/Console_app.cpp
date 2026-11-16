#include "adapters/Console_app.h"

#include <charconv>
#include <iomanip>
#include <istream>
#include <locale>
#include <ostream>
#include <sstream>
#include <stdexcept>

namespace {

    struct InputEnded {};

    std::string trim(std::string_view text) {
        const std::size_t first = text.find_first_not_of(" \t\r\n");
        if (first == std::string_view::npos) {
            return {};
        }
        const std::size_t last = text.find_last_not_of(" \t\r\n");
        return std::string(text.substr(first, last - first + 1));
    }

    std::string sourceNumberText(double value) {
        char buffer[128];
        const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value);
        if (result.ec != std::errc{}) {
            throw std::runtime_error("Не удалось отобразить число");
        }
        return {buffer, result.ptr};
    }

    std::string numberText(double value) {
        std::ostringstream out;
        out.imbue(std::locale::classic());
        out << std::fixed << std::setprecision(2) << value;
        std::string text = out.str();
        text.erase(text.find_last_not_of('0') + 1);
        if (text.back() == '.') {
            text.pop_back();
        }
        return text;
    }

} // namespace

ConsoleApp::ConsoleApp(EvaluationFacade &facade, std::istream &in, std::ostream &out) :
    facade_(facade), in_(in), out_(out) {}

void ConsoleApp::run() {
    try {
        while (true) {
            printMenu();
            const std::string choice = readLine("> ");
            if (choice == "0") {
                return;
            }
            try {
                if (choice == "1") {
                    addStudent();
                } else if (choice == "2") {
                    addCriterion();
                } else if (choice == "3") {
                    evaluate();
                } else if (choice == "4") {
                    cancelEvaluation();
                } else if (choice == "5") {
                    students();
                } else if (choice == "6") {
                    criteria();
                } else if (choice == "7") {
                    evaluations();
                } else if (choice == "8") {
                    result();
                } else if (choice == "9") {
                    analytics();
                } else if (choice == "10") {
                    exportResults();
                } else {
                    out_ << "Неизвестный пункт меню: «" << choice << "»\n";
                }
            } catch (const std::exception &error) {
                out_ << "Ошибка: " << error.what() << '\n';
            }
        }
    } catch (const InputEnded &) {
    }
}

void ConsoleApp::printMenu() {
    out_ << "\nПОС - преподавательская оценка студентов\n"
         << "1 - добавить студента\n"
         << "2 - добавить критерий\n"
         << "3 - выставить или исправить оценку\n"
         << "4 - отменить оценку\n"
         << "5 - студенты\n"
         << "6 - критерии\n"
         << "7 - оценки студента\n"
         << "8 - итог студента\n"
         << "9 - аналитика группы\n"
         << "10 - экспорт итогов в CSV\n"
         << "0 - выход\n";
}

void ConsoleApp::addStudent() {
    const std::string id = readLine("ID студента: ");
    const std::string name = readLine("Имя студента: ");
    facade_.addStudent(id, name);
    out_ << "Студент добавлен: " << id << ' ' << name << '\n';
}

void ConsoleApp::addCriterion() {
    const std::string id = readLine("ID критерия: ");
    const std::string name = readLine("Название критерия: ");
    const double maxScore = readDouble("Максимальный балл: ");
    const double weight = readDouble("Вес (0, 1]: ");
    facade_.addCriterion(id, name, maxScore, weight);
    out_ << "Критерий добавлен: " << id << ' ' << name << '\n';
}

void ConsoleApp::evaluate() {
    const std::string studentId = readLine("ID студента: ");
    const std::string criterionId = readLine("ID критерия: ");
    const double score = readDouble("Балл: ");
    facade_.evaluate(studentId, criterionId, score);
    out_ << "Оценка сохранена: " << studentId << ", " << criterionId << ", " << sourceNumberText(score) << '\n';
}

void ConsoleApp::cancelEvaluation() {
    const std::string studentId = readLine("ID студента: ");
    const std::string criterionId = readLine("ID критерия: ");
    facade_.cancelEvaluation(studentId, criterionId);
    out_ << "Оценка отменена: " << studentId << ", " << criterionId << '\n';
}

void ConsoleApp::students() {
    const std::vector<Student> values = facade_.students();
    if (values.empty()) {
        out_ << "Студентов нет.\n";
        return;
    }
    for (const Student &student: values) {
        out_ << student.id().value() << " | " << student.name() << '\n';
    }
}

void ConsoleApp::criteria() {
    const std::vector<Criterion> values = facade_.criteria();
    if (values.empty()) {
        out_ << "Рубрикатор пуст.\n";
        return;
    }
    for (const Criterion &criterion: values) {
        out_ << criterion.id().value() << " | " << criterion.name()
             << " | максимум " << sourceNumberText(criterion.maxScore())
             << " | вес " << sourceNumberText(criterion.weight()) << '\n';
    }
}

void ConsoleApp::evaluations() {
    const std::string studentId = readLine("ID студента: ");
    const std::vector<Evaluation> values = facade_.evaluations(studentId);
    if (values.empty()) {
        out_ << "Оценок нет.\n";
        return;
    }
    for (const Evaluation &evaluation: values) {
        out_ << evaluation.criterionId().value() << " | " << sourceNumberText(evaluation.score()) << '\n';
    }
}

void ConsoleApp::result() {
    const std::string studentId = readLine("ID студента: ");
    const IResultPolicy &policy = readPolicy();
    const double value = facade_.result(studentId, policy);
    out_ << "Итог: " << studentId << " = " << numberText(value) << " / 10 (" << policy.id() << ")\n";
}

void ConsoleApp::analytics() {
    const IResultPolicy &policy = readPolicy();
    const GroupAnalytics value = facade_.analytics(policy);
    out_ << "Студентов: " << value.studentCount << ", оценок: " << value.evaluationCount << '\n';
    if (!value.average.has_value()) {
        out_ << "Итогов для аналитики нет.\n";
        return;
    }
    out_ << "Средний итог: " << numberText(*value.average)
         << ", минимум: " << numberText(*value.minimum)
         << ", максимум: " << numberText(*value.maximum) << '\n';
}

void ConsoleApp::exportResults() {
    const std::string path = readLine("Путь к CSV: ");
    const IResultPolicy &policy = readPolicy();
    facade_.exportResults(path, policy);
    out_ << "Итоги экспортированы: " << path << '\n';
}

std::string ConsoleApp::readLine(std::string_view prompt) {
    out_ << prompt << std::flush;
    std::string line;
    if (!std::getline(in_, line)) {
        throw InputEnded{};
    }
    return trim(line);
}

double ConsoleApp::readDouble(std::string_view prompt) {
    const std::string text = readLine(prompt);
    std::size_t parsed = 0;
    double value = 0.0;
    try {
        value = std::stod(text, &parsed);
    } catch (const std::logic_error &) {
        throw std::invalid_argument("Ожидалось число: «" + text + "»");
    }
    if (parsed != text.size()) {
        throw std::invalid_argument("Ожидалось число: «" + text + "»");
    }
    return value;
}

const IResultPolicy &ConsoleApp::readPolicy() {
    const std::string id = readLine("Правило (zero - пропуски как 0, strict - все оценки обязательны): ");
    if (id == "zero") {
        return missingAsZero_;
    }
    if (id == "strict") {
        return requireComplete_;
    }
    throw std::invalid_argument("Неизвестное правило расчёта: " + id);
}

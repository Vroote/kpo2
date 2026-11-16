#include "adapters/Csv_result_exporter.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <locale>
#include <sstream>
#include <stdexcept>

namespace {

    std::string csvField(const std::string &text) {
        if (text.find_first_of(",\"\r\n") == std::string::npos) {
            return text;
        }
        std::string result = "\"";
        for (char c: text) {
            if (c == '"') {
                result += '"';
            }
            result += c;
        }
        result += '"';
        return result;
    }

} // namespace

void CsvResultExporter::exportResults(const std::string &path, const std::vector<ResultLine> &lines) const {
    if (path.empty()) {
        throw std::invalid_argument("Путь для экспорта не может быть пустым");
    }

    std::ostringstream csv;
    csv.imbue(std::locale::classic());
    csv << "student_id,student_name,result,policy\r\n" << std::fixed << std::setprecision(2);
    for (const ResultLine &line: lines) {
        if (!std::isfinite(line.result) || line.result < 0.0 || line.result > 10.0) {
            throw std::invalid_argument("Экспортируемый итог должен быть в диапазоне [0, 10]");
        }
        csv << csvField(line.studentId) << ',' << csvField(line.studentName) << ',' << line.result << ','
            << csvField(line.policy) << "\r\n";
    }

    try {
        std::ofstream file;
        file.exceptions(std::ios::failbit | std::ios::badbit);
        file.open(path, std::ios::binary | std::ios::trunc);
        file << csv.str();
        file.flush();
        file.close();
    } catch (const std::ios_base::failure &) {
        throw std::runtime_error("Не удалось записать CSV: " + path);
    }
}

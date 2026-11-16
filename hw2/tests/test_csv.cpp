#include <limits>
#include <stdexcept>

#include <gtest/gtest.h>

#include "adapters/Csv_result_exporter.h"
#include "Test_support.h"

TEST(CsvExporter, CS01_HeaderAndNumericResult) {
    TempDirectory temp;
    const std::string path = temp.file();
    CsvResultExporter().exportResults(path, {{"s1", "Иван", 6.25, "zero"}});
    EXPECT_EQ(readFile(path), "student_id,student_name,result,policy\r\ns1,Иван,6.25,zero\r\n");
}

TEST(CsvExporter, CS02_EscapesCommaQuoteAndNewlines) {
    TempDirectory temp;
    const std::string path = temp.file();
    CsvResultExporter().exportResults(path, {{"s,1", "Иван \"Первый\"\nПетров\rX", 10, "strict"}});
    EXPECT_EQ(readFile(path), "student_id,student_name,result,policy\r\n"
                              "\"s,1\",\"Иван \"\"Первый\"\"\nПетров\rX\",10.00,strict\r\n");
}

TEST(CsvExporter, CS03_EmptyGroupCreatesOnlyHeader) {
    TempDirectory temp;
    const std::string path = temp.file();
    CsvResultExporter().exportResults(path, {});
    EXPECT_EQ(readFile(path), "student_id,student_name,result,policy\r\n");
}

TEST(CsvExporter, CS04_UnwritablePathReportsError) {
    TempDirectory temp;
    EXPECT_THROW(CsvResultExporter().exportResults(temp.path().string(), {}), std::runtime_error);
    EXPECT_THROW(CsvResultExporter().exportResults(temp.file("missing/results.csv"), {}), std::runtime_error);
}

TEST(CsvExporter, CS05_InvalidResultDoesNotTruncateExistingFile) {
    TempDirectory temp;
    const std::string path = temp.file();
    CsvResultExporter exporter;
    exporter.exportResults(path, {{"s1", "Иван", 8, "zero"}});
    const std::string before = readFile(path);
    EXPECT_THROW(exporter.exportResults(path, {{"s1", "Иван", std::numeric_limits<double>::quiet_NaN(), "zero"}}),
                 std::invalid_argument);
    EXPECT_EQ(readFile(path), before);
}

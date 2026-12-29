// Test program for storage_operations.h
#include <iostream>
#include "storage_operations.h"

int failures = 0;

// Pre: none. Post: prints PASS or FAIL and counts failures.
void check(bool condition, const std::string& testName)
{
    std::cout << (condition ? "PASS: " : "FAIL: ") << testName << '\n';
    if (!condition) ++failures;
}

int main()
{
    std::vector<Marksheet> sheets;
    std::string error;
    const std::vector<std::string> names = {"id", "name", "marks"};
    const std::vector<std::string> types = {"str", "str", "int"};

    check(createMarksheet(sheets, "students", names, types, error), "create marksheet");
    check(!createMarksheet(sheets, "students", names, types, error), "reject duplicate name");
    check(!createMarksheet(sheets, "big", std::vector<std::string>(11, "c"),
          std::vector<std::string>(11, "int"), error), "reject 11 columns");
    check(!createMarksheet(sheets, "bad", {"x"}, {"float"}, error), "reject unknown type");

    Marksheet* sheet = findMarksheet(sheets, "students");
    check(sheet != nullptr, "find marksheet");
    check(findMarksheet(sheets, "nothing") == nullptr, "missing marksheet gives nullptr");
    if (sheet == nullptr) return 1;

    check(insertRow(*sheet, 1, {"001", "Adam", "85"}, error), "insert at LOC 1");
    check(insertRow(*sheet, 2, {"003", "Shuichi", "78"}, error), "insert at end");
    check(insertRow(*sheet, 2, {"002", "Zaim", "90"}, error), "insert in middle");
    check(sheet->rows[1][1] == "Zaim" && sheet->rows[2][1] == "Shuichi", "row order");
    check(!insertRow(*sheet, 4, {"004", "Li Xin", "abc"}, error), "reject invalid int");
    check(!insertRow(*sheet, 0, {"004", "Li Xin", "80"}, error), "reject LOC 0");
    check(!insertRow(*sheet, 5, {"004", "Li Xin", "80"}, error), "reject LOC too big");
    check(!insertRow(*sheet, 4, {"004", "Li Xin"}, error), "reject wrong value count");
    check(sheet->rows.size() == 3, "bad input leaves data unchanged");

    check(updateRow(*sheet, "id", "003", "marks", "33", error), "update row");
    check(sheet->rows[2][2] == "33", "new value saved");
    check(!updateRow(*sheet, "id", "003", "marks", "abc", error), "reject bad update");
    check(!updateRow(*sheet, "id", "999", "marks", "1", error), "update missing row");
    check(dropRow(*sheet, "id", "002", error), "drop row");
    check(countRows(*sheet) == 2, "count after drop");
    check(!dropRow(*sheet, "age", "1", error), "drop unknown column");

    std::cout << "Failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}

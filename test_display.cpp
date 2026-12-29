#include <iostream>
#include "display.h"

// temporary test only: not part of the group program
int main()
{
    Marksheet sheet;
    sheet.name = "students";
    sheet.columnNames = {"id", "name", "marks"};
    sheet.columnTypes = {"str", "str", "int"};
    sheet.rows = {{"001", "Ali", "85"}, {"002", "Sarah", "90"}};

    std::cout << "SCREEN\n" << formatScreen(sheet);
    std::cout << "\nFILE\n" << formatFile(sheet);
    std::cout << "\nTABLE\n" <<formatTable(sheet);
}

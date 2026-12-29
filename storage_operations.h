#ifndef STORAGE_OPERATIONS_H
#define STORAGE_OPERATIONS_H

#include <cctype>
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <string>
#include <vector>

const std::size_t MAX_COLUMNS = 10;

struct Marksheet
{
    std::string name;
    std::vector<std::string> columnNames;
    std::vector<std::string> columnTypes;
    std::vector<std::vector<std::string>> rows;
};

// Pre:  none.
// Post: returns a pointer to the marksheet with this name, or nullptr.
//       The pointer is valid until the vector is next changed.
Marksheet* findMarksheet(std::vector<Marksheet>& sheets, const std::string& name)
{
    for (Marksheet& sheet : sheets) {
        if (sheet.name == name) return &sheet;
    }
    return nullptr;
}

// Pre:  none.
// Post: returns true if text is a whole number that fits in an int.
bool isValidInt(const std::string& text)
{
    if (text.empty() || std::isspace(static_cast<unsigned char>(text[0]))) return false;
    char* end = nullptr;
    errno = 0;
    const long number = std::strtol(text.c_str(), &end, 10);
    return end == text.c_str() + text.size() && errno != ERANGE
        && number >= INT_MIN && number <= INT_MAX;
}

// Pre:  none.
// Post: if valid, a new marksheet is added and true is returned.
//       Otherwise sheets is unchanged and error explains why.
bool createMarksheet(std::vector<Marksheet>& sheets, const std::string& name,
                     const std::vector<std::string>& columnNames,
                     const std::vector<std::string>& columnTypes,
                     std::string& error)
{
    if (name.empty()) {
        error = "marksheet name is empty";
        return false;
    }
    if (findMarksheet(sheets, name) != nullptr) {
        error = "marksheet already exists: " + name;
        return false;
    }
    if (columnNames.empty() || columnNames.size() > MAX_COLUMNS) {
        error = "marksheet needs 1 to 10 columns";
        return false;
    }
    if (columnNames.size() != columnTypes.size()) {
        error = "every column needs one type";
        return false;
    }
    for (std::size_t i = 0; i < columnNames.size(); ++i) {
        if (columnNames[i].empty()) {
            error = "column name is empty";
            return false;
        }
        if (columnTypes[i] != "str" && columnTypes[i] != "int") {
            error = "type must be str or int";
            return false;
        }
        for (std::size_t j = 0; j < i; ++j) {
            if (columnNames[j] == columnNames[i]) {
                error = "duplicate column: " + columnNames[i];
                return false;
            }
        }
    }
    Marksheet sheet;
    sheet.name = name;
    sheet.columnNames = columnNames;
    sheet.columnTypes = columnTypes;
    sheets.push_back(sheet);
    return true;
}

// Pre:  sheet was made by createMarksheet. values have no surrounding quotes.
//       location starts at 1.
// Post: if valid, the row is placed at location (later rows move down) and
//       true is returned. Otherwise sheet is unchanged and error is set.
bool insertRow(Marksheet& sheet, int location,
               const std::vector<std::string>& values, std::string& error)
{
    const int rowCount = static_cast<int>(sheet.rows.size());
    if (location < 1 || location > rowCount + 1) {
        error = "invalid LOC";
        return false;
    }
    if (values.size() != sheet.columnNames.size()) {
        error = "wrong number of values";
        return false;
    }
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (sheet.columnTypes[i] == "int" && !isValidInt(values[i])) {
            error = "invalid int in column " + sheet.columnNames[i];
            return false;
        }
    }
    sheet.rows.insert(sheet.rows.begin() + (location - 1), values);
    return true;
}

// Pre:  none.
// Post: returns the position of the column, or -1 if it does not exist.
int findColumn(const Marksheet& sheet, const std::string& columnName)
{
    for (std::size_t i = 0; i < sheet.columnNames.size(); ++i) {
        if (sheet.columnNames[i] == columnName) return static_cast<int>(i);
    }
    return -1;
}

// Pre:  sheet was made by createMarksheet. Values have no surrounding quotes.
// Post: every row whose keyColumn equals keyValue gets newValue in
//       targetColumn. Returns false and sets error if nothing was changed.
bool updateRow(Marksheet& sheet, const std::string& keyColumn,
               const std::string& keyValue, const std::string& targetColumn,
               const std::string& newValue, std::string& error)
{
    const int key = findColumn(sheet, keyColumn);
    const int target = findColumn(sheet, targetColumn);
    if (key < 0 || target < 0) {
        error = "column not found";
        return false;
    }
    if (sheet.columnTypes[target] == "int" && !isValidInt(newValue)) {
        error = "invalid int in column " + targetColumn;
        return false;
    }
    bool found = false;
    for (std::vector<std::string>& row : sheet.rows) {
        if (row[key] == keyValue) {
            row[target] = newValue;
            found = true;
        }
    }
    if (!found) error = "no matching row";
    return found;
}

// Pre:  sheet was made by createMarksheet.
// Post: every row whose keyColumn equals keyValue is removed.
//       Returns false and sets error if nothing was removed.
bool dropRow(Marksheet& sheet, const std::string& keyColumn,
             const std::string& keyValue, std::string& error)
{
    const int key = findColumn(sheet, keyColumn);
    if (key < 0) {
        error = "column not found";
        return false;
    }
    bool found = false;
    std::size_t i = 0;
    while (i < sheet.rows.size()) {
        if (sheet.rows[i][key] == keyValue) {
            sheet.rows.erase(sheet.rows.begin() + i);
            found = true;
        } else {
            ++i;
        }
    }
    if (!found) error = "no matching row";
    return found;
}

// Pre:  none.
// Post: returns the number of student rows.
std::size_t countRows(const Marksheet& sheet)
{
    return sheet.rows.size();
}

#endif

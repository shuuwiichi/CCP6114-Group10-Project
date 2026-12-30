#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cctype>
#include <sstream>
#include "storage_operations.h"

std::string trim(const std::string& text)
{   //trim cuts down whitespace between instructions e.g '   PRINT blblablabalbal   ' becomes 'PRINT blblablabalbal' as mentioned in documentations
    std::size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}

//match keyword only at word boundary
bool startsWithCommand(const std::string& text, const std::string& keyword)
{
    return text.compare(0, keyword.size(), keyword) == 0 &&
        (text.size() == keyword.size() ||
         std::isspace(static_cast<unsigned char>(text[keyword.size()])));
}

//nom nom whitespace go bye bye + required punctuation char
bool consume(const std::string& text, std::size_t& pos, char expected)
{
    std::size_t cursor = pos;
    while (cursor < text.size() && std::isspace(static_cast<unsigned char>(text[cursor]))) ++cursor;
    if (cursor >= text.size() || text[cursor] != expected) return false;
    pos = cursor + 1;
    return true;
}

//read quoted string, preserve contents (commas, spaces etc)
bool readQuoted(const std::string& text, std::size_t& pos, std::string& value)
{
    std::size_t cursor = pos;
    std::string result;
    if (!consume(text, cursor, '"')) return false;
    while (cursor < text.size()) {
        char ch = text[cursor++];
        if (ch == '"') { value = result; pos = cursor; return true; }
        if (ch == '\\') {
            if (cursor == text.size()) return false;
            ch = text[cursor++];
            if (ch != '"' && ch != '\\') return false;
        }
        result += ch;
    }
    return false;
}

bool validName(const std::string& name)
{
    if (name.empty()) return false;
    for (char ch:name)
        if (!std::isalnum(static_cast<unsigned char>(ch)) && ch != '_') return false;
    return true;
}

//parse arguments for create marksheets
bool executeCreate(const std::string& argument, std::vector<Marksheet>& sheets, std::string& error)
{
    error = "invalid CREATE MARKSHEET syntax!";
    std::size_t pos = argument.find('(');
    if (pos == std::string::npos) return false;
    std::string name = trim(argument.substr(0,pos));
    if (!validName(name)) return false;
    ++pos;
    if (!consume(argument, pos, '{')) return false;
    std::vector<std::string> names,types;
    while (!consume(argument, pos, '}'))
    {
        std::string  column, type;
        if(!readQuoted(argument, pos, column) || !consume(argument, pos, ':') || !readQuoted(argument, pos, type)) return false;
        names.push_back(column);
        types.push_back(type);
        if (consume(argument, pos, '}')) break;
        if (!consume(argument, pos, ',')) return false;
    }
    if (!consume(argument, pos, ')') || !trim(argument.substr(pos)).empty()) return false;
    //limited to one-marksheet only, storage should support more
    if (!sheets.empty()) {error = "only one marksheet is supported!"; return false;}
    error.clear();
    return createMarksheet(sheets, name, names, types, error);
}

//parse insert arguments + retain quote info until type checking
bool executeInsert(const std::string& argument, std::vector<Marksheet>& sheets, std::string& error)
{
    error = "invalid INSERT INTO syntax!";
    std::size_t bracket = argument.find('[');
    if (bracket == std::string::npos) return false;
    std::istringstream prefix(argument.substr(0,bracket));
    std::string name, loc, number, set, extra;
    if (!(prefix >> name >> loc >> number >> set) || prefix >> extra || loc != "LOC" || set != "SET" || !validName(name)) return false;
    if (!isValidInt(number)) { error = "invalid LOC integer!"; return false;}
    int location = std::stoi(number);
    Marksheet* sheet = findMarksheet(sheets, name);
    if (!sheet) { error = "marksheet not found: " + name; return false;}
    std::vector<std::string> values;
    std::vector<bool> quoted;
    std::size_t pos = bracket + 1;
    while (true) { 
        while (pos < argument.size() && std::isspace(static_cast<unsigned char>(argument[pos]))) ++pos;
        if(pos == argument.size())return false;
        std::string value;
        bool isQuoted = argument[pos] == '"';
        if (isQuoted) {
            if (!readQuoted(argument, pos, value)) return false;
        } else {
            std::size_t end = argument.find_first_of(",]", pos);
            if (end == std::string::npos)return false;
            value = trim(argument.substr(pos,end - pos));
            if(value.empty() || value.find('"') != std::string::npos) return false;
            pos = end;
        }
        values.push_back(value);
        quoted.push_back(isQuoted);
        if (consume(argument, pos, ']')) break;
        if(!consume(argument, pos, ',')) return false;
    }
    if (!trim(argument.substr(pos)).empty()) return false;
    if (values.size() == sheet->columnTypes.size()) {
        for (std::size_t i = 0; i < values.size(); ++i) {
            if (quoted[i] != (sheet->columnTypes[i] == "str")) {
                error = "incorrect literal type in column " + sheet->columnNames[i];
                return false;
            }
        }
    }
    error.clear();
    return insertRow(*sheet, location, values, error);
}

//temp csv preview (to be replaced by li xin's formatter)
std::string csvCell(const std::string& value)
{
    if (value.find_first_of(",\"\r\n")== std::string::npos) return value;
    std::string result = "\"";
    for (char ch: value) { if (ch == '"') result += '"'; result += ch;}
    return result + '"';
}

void previewMarksheet(const Marksheet& sheet)
{
    std::cout << '-';
    for(std::size_t i = 0; i < sheet.columnNames.size(); ++i)
        std::cout<<','<<static_cast<char>('A' + i);
    std::cout << "\n0";
    for (const std::string& value : sheet.columnNames) std::cout << ',' << csvCell(value);
    std::cout << "\n";
    for (std::size_t i = 0; i < sheet.rows.size(); ++i) {
        std::cout << i + 1;
        for (const std::string& value : sheet.rows[i]) std::cout << ',' << csvCell(value);
        std::cout << '\n';
    }
}

//reads identifier/keyword without advancing upon failure (edge case patch fahhhh)
bool readWord(const std::string& text, std::size_t& pos, std::string& word)
{
    std::size_t cursor = pos;
    while (cursor < text.size() && std::isspace(static_cast<unsigned char>(text[cursor]))) ++cursor;
    std::size_t start = cursor;
    while (cursor < text.size() && (std::isalnum(static_cast<unsigned char>(text[cursor])) || text[cursor] == '_')) ++cursor;
    if (cursor == start) return false;
    word = text.substr(start, cursor - start);
    pos = cursor;
    return true;
}

bool consumeWord(const std::string& text, std::size_t& pos, const std::string& expected)
{
    std::size_t cursor = pos;
    std::string word;
    if (!readWord(text, cursor, word) || word != expected) return false;
    pos = cursor;
    return true;
}

//literal is either a quoted string or a whole integer (another edge case patch i hate this)
bool readLiteral(const std::string& text, std::size_t& pos, std::string& value, bool& quoted)
{
    std::size_t cursor = pos;
    while (cursor < text.size() && std::isspace(static_cast<unsigned char>(text[cursor]))) ++cursor;
    if (cursor == text.size()) return false;
    if (text[cursor] == '"') {
        if (!readQuoted(text, cursor, value)) return false;
        quoted = true;
    } else {
        std::size_t start = cursor;
        if (text[cursor] == '+' || text[cursor] == '-') ++cursor;
        while (cursor < text.size() && std::isdigit(static_cast<unsigned char>(text[cursor]))) ++cursor;
        std::string result = text.substr(start, cursor - start);
        if (!isValidInt(result)) return false;
        value = result;
        quoted = false;
    }
    pos = cursor;
    return true;
}

//parse completed conditional expression before changing stored rows
bool executeConditional(const std::string& argument, std::vector<Marksheet>& sheets, bool updating, std::string& error)
{
    error = updating ? "invalid UPDATE syntax!" : "invalid DROP FROM syntax!";
    std::size_t pos = 0;
    std::string name, keyColumn, keyValue, targetColumn, newValue;
    bool keyQuoted = false, newQuoted = false;
    if (!readWord(argument, pos, name) || !consumeWord(argument, pos, "LOC") ||
        !consumeWord(argument, pos, name) || !consume(argument, pos, '[') ||
        !consumeWord(argument, pos, name) || !consume(argument, pos, '[') ||
        !readQuoted(argument, pos, keyColumn) || !consume(argument, pos, ']')) return false;
    while (pos < argument.size() && std::isspace(static_cast<unsigned char>(argument[pos]))) ++pos;
    if (argument.compare(pos, 2, "==") != 0) return false;
    pos += 2;
    if (!readLiteral(argument, pos, keyValue, keyQuoted)) return false;
    if (updating && (!consume(argument, pos, ',') || !readQuoted(argument, pos, targetColumn))) return false;
    if (!consume(argument, pos, ']')) return false;
    if (updating && (!consumeWord(argument, pos, "SET") || !readLiteral(argument, pos, newValue, newQuoted))) return false;
    if (!trim(argument.substr(pos)).empty()) return false;
    Marksheet* sheet = findMarksheet(sheets, name);
    if (!sheet) { error = "marksheet not found: " + name; return false; }
    int key = findColumn(*sheet, keyColumn);
    if (key < 0) { error = "column not found: " + keyColumn; return false; }
    if (keyQuoted != (sheet->columnTypes[key] == "str")) {
        error = "incorrect literal type in key column " + keyColumn; return false;
    }
    if (updating) {
        int target = findColumn(*sheet, targetColumn);
        if (target < 0) { error = "column not found: " + targetColumn; return false; }
        if (newQuoted != (sheet->columnTypes[target] == "str")) {
            error = "incorrect literal type in target column " + targetColumn; return false;
        }
        error.clear();
        return updateRow(*sheet, keyColumn, keyValue, targetColumn, newValue, error);
    }
    error.clear();
    return dropRow(*sheet, keyColumn, keyValue, error);
}

bool inspectInstruction(const std::string& instruction, std::vector<Marksheet>& sheets)
{
    std::cout << "> " << instruction << ";\n";
    const std::vector<std::string> keywords = {
        "CREATE FILE", "MARKBOOKS", "CREATE MARKSHEET", "MARKSHEETS", "INSERT INTO", "PRINT", "UPDATE", "DROP FROM", "LEN"};
    for (const std::string& keyword : keywords) {
        if (!startsWithCommand(instruction, keyword)) continue;
        std::string argument = trim(instruction.substr(keyword.size()));
        std::string error;
        bool ok = true;
        if (keyword == "CREATE MARKSHEET") ok = executeCreate(argument, sheets, error);
        else if (keyword == "INSERT INTO") ok = executeInsert(argument, sheets, error);
        else if (keyword == "UPDATE" || keyword == "DROP FROM")
            ok = executeConditional(argument, sheets, keyword == "UPDATE", error);
        else if (keyword == "MARKSHEETS" || keyword == "MARKBOOKS") {
            if (!argument.empty()) { ok = false; error = "unexpected argument"; }
            else if (keyword == "MARKBOOKS") std::cout << "Execution pending: file module\n";
            else for (const Marksheet& sheet : sheets) std::cout << sheet.name << '\n';
        } else if (keyword == "PRINT" || keyword == "LEN") {
            Marksheet* sheet = findMarksheet(sheets, argument);
            if (!sheet) { ok = false; error = "marksheet not found or missing name: " + argument; }
            else if (keyword == "PRINT") previewMarksheet(*sheet);
            else std::cout << countRows(*sheet) << '\n';
        } else if (argument.empty()) { ok = false; error = "missing filename"; }
        else std::cout << "Execution pending: file module\n";
        if (!ok) std::cout << "Error: " << error << '\n';
        return ok;
    }
    std::cout << "Error: unknown command!\n";
    return false;
}

int main()
{
    //temporary test
    std::ifstream input("test.ms");
    if (!input) {
        std::cerr << "Error: cannot open test.ms!\n";
        return 1;
    }
    std::vector<Marksheet> sheets; //shared state for all instruction
    std::string pending;
    char ch;
    bool inQuotes = false;
    bool escaped = false;
    bool hadError = false;
    while (input.get(ch)) {
        if (escaped) { pending += ch; escaped = false; continue; }
        if (inQuotes && ch == '\\') { pending += ch; escaped = true; continue; }
        if (ch == '"') inQuotes = !inQuotes;
        if ( ch == ';' && !inQuotes)
        {
            std::string instruction = trim(pending);
            if (!instruction.empty() && !inspectInstruction(instruction, sheets)) hadError = true;
            pending.clear();
        } else{
            pending += ch;
        }
    }
    if (input.bad()) {
        std::cerr << "Error reading input file!\n";
        return 1;
    }
    if (escaped || inQuotes || !trim(pending).empty()) {
        std::cerr << "Error: unfinished instruction or unmatched quote!\n";
        return 1;
    }
    return hadError ? 1 : 0;
}
//if u have any questions abt the code ask me - shu
//merry christmas
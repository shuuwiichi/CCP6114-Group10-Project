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
    while(pos < text.size() && std::isspace(static_cast<unsigned char>(text[pos]))) ++pos;
    if (pos == text.size() || text[pos] != expected) return false;
    ++pos;
    return true;
}

//read quoted string, preserve contents (commas, spaces etc)
bool readQuoted(const std::string& text, std::size_t& pos, std::string& value)
{
    if (!consume(text, pos, '"'))return false;
    std::size_t end = text.find('"', pos);
    if (end == std::string::npos) return false;
    value = text.substr(pos, end - pos);
    pos = end + 1;
    return true;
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
    if (!isValidInt(number)) { error = "invalid LOC interger!"; return false;}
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

void inspectInstruction(const std::string& instruction)
{ //checks if the instruction is valid
    std::cout << "\n> " << instruction << ";\n";
    const std::vector<std::string> keywords = {
        "CREATE FILE", "MARKBOOKS", "CREATE MARKSHEET", "MARKSHEETS", "INSERT INTO", "PRINT", "UPDATE", "DROP FROM", "LEN"}; //len stands for length (outputs number of rows in marksheet)
    for (const std::string& keyword : keywords) {
        if (!startsWithCommand(instruction, keyword) ) continue;
        std::string argument = trim(instruction.substr(keyword.size()));
        std::cout << "Command: " << keyword << '\n';
        if ( keyword == "MARKBOOKS" || keyword == "MARKSHEETS" ) {
            if (!argument.empty()) std::cout << "Error: unexpected argument\n";
            else std::cout << "Recognized; execution pending\n";
        } else if ( keyword == "CREATE FILE" || keyword == "PRINT" || keyword == "LEN") {
            if (argument.empty()) std::cout << "Error: missing argument\n";
            else std::cout << "Argument: " << argument << "\nExecution pending\n";
        } else {
            std::cout << "Raw arguments: " << argument << "\nDetailed parsing and execution pending\n";
        }
        return;
    }
    std::cout << "Error: unknown command\n";
}

int main()
{
    //temporary test
    std::ifstream input("test.ms");
    if (!input) {
        std::cerr << "Error: test.ms isn't in the directory bro wtf do you want me to do\n";
        return 1;
    }
    std::vector<Marksheet> sheets; //shared state for all instruction
    std::string pending;
    char ch;
    bool inQuotes = false;
    while (input.get(ch)) {
        if (ch == '"') inQuotes = !inQuotes;
        if ( ch == ';' && !inQuotes)
        {
            std::string instruction = trim(pending);
            if (!instruction.empty()) inspectInstruction(instruction);
            pending.clear();
        } else{
            pending += ch;
        }
    }
    if (input.bad()) {
        std::cerr << "Error reading input file, i am illiterate\n";
        return 1;
    }
    if (inQuotes || !trim(pending).empty()) {
        std::cerr << "Error: unfinished instruction or unmatched quote\n";
        return 1;
    }
    return 0;
}
//if u have any questions abt the code ask me - shu
//merry christmas
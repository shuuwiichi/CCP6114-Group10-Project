// *********************************************************
// Program: marksheet.cpp
// Course: CCP6114 Programming Fundamentals
// Lecture Class: TC1L
// Tutorial Class: TT1L
// Trimester: 2630
// Member_1: 262UC25394 | Yee Yun Jo | YEE.YUN.JO1@student.mmu.edu.my | 0128839945
// Member_2: 262UC2537C | Adam Syahmi Suhaimi | ADAM.SYAHMI.SUHAIMI1@student.mmu.edu.my | 0193272648
// Member_3: 262UC2546L | Zaiim Tauheed Irfan | ZAIIM.TAUHEED.IRFAN1@student.mmu.edu.my | 01154277275
// Member_4: 262UC252JN | Eng Li Xin | ENG.LI.XIN1@student.mmu.edu.my | 01137321364
// *********************************************************
// Task Distribution
// Yee Yun Jo: Interpreter and integration
// Adam Syahmi Suhaimi: Storage operations
// Zaiim Tauheed Irfan: File input + output
// Eng Li Xin: Display formatting
// *********************************************************


#include <iostream>
#include <string>
#include <vector>
#include <cctype>
#include <sstream>
#include "storage_operations.h"
#include "file_io.h"
#include "display.h"

std::string trim(const std::string& text)
{   // Remove leading and trailing whitespace; preserve internal whitespace.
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

// Skip whitespace and consume required punctuation; leave pos unchanged on failure.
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

//read identifier/keyword
bool readWord(const std::string& text, std::size_t& pos, std::string& word)
{
    std::size_t cursor = pos;
    while (cursor < text.size() && std::isspace(static_cast<unsigned char>(text[cursor]))) ++cursor;
    std::size_t start = cursor;
    while (cursor < text.size() && (std::isalnum(static_cast<unsigned char>(text[cursor])) || text[cursor] == '_')) ++cursor;
    if (cursor == start) return false; //doesnt advance on failure now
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

//(quoted string or a whole integer)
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

//valid portable .txt basename is returned; no directory paths are accepted
bool parseOutputName(const std::string& argument, std::string& filename)
{
    std::size_t pos = 0;
    if (!argument.empty() && argument[0] == '"') {
        if (!readQuoted(argument, pos, filename) ||
            !trim(argument.substr(pos)).empty()) return false;
    } else {
        filename = argument;
    }
    if (filename.size() <= 4 || filename[0] == '.' ||
        filename.substr(filename.size() - 4) != ".txt") return false;
    for (char ch : filename) {
        if (!std::isalnum(static_cast<unsigned char>(ch)) &&
            ch != '_' && ch != '-' && ch != '.') return false;
    }
    // Reject Windows device names even on other platforms.
    std::string stem = filename.substr(0, filename.find('.'));
    for (char& ch : stem) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    if (stem == "CON" || stem == "PRN" || stem == "AUX" || stem == "NUL" ||
        (stem.size() == 4 && (stem.substr(0, 3) == "COM" || stem.substr(0, 3) == "LPT")
         && stem[3] >= '1' && stem[3] <= '9')) return false;
    return true;
}
//echo is buffered once; the command executes or an error is buffered. (failed command does not change the marksheet or replace an active output.)
bool inspectInstruction(const std::string& instruction,
                        std::vector<Marksheet>& sheets, IoContext& io)
{
    appendBoth(io, formatEcho(instruction));
    const std::vector<std::string> keywords = {
        "CREATE FILE", "MARKBOOKS", "CREATE MARKSHEET", "MARKSHEETS",
        "INSERT INTO", "PRINT", "UPDATE", "DROP FROM", "LEN"};
    for (const std::string& keyword : keywords) {
        if (!startsWithCommand(instruction, keyword)) continue;
        std::string argument = trim(instruction.substr(keyword.size()));
        std::string error;
        bool ok = true;

        if (keyword == "CREATE FILE") {
            std::string filename;
            if (!parseOutputName(argument, filename)) {
                ok = false;
                error = "expected a portable .txt filename (no directory path)";
            } else {
                ok = cmdCreateFile(io, filename, error);
            }
        } else if (keyword == "CREATE MARKSHEET") {
            ok = executeCreate(argument, sheets, error);
        } else if (keyword == "INSERT INTO") {
            ok = executeInsert(argument, sheets, error);
        } else if (keyword == "UPDATE" || keyword == "DROP FROM") {
            ok = executeConditional(argument, sheets, keyword == "UPDATE", error);
        } else if (keyword == "MARKBOOKS" || keyword == "MARKSHEETS") {
            if (!argument.empty()) {
                ok = false;
                error = "unexpected argument";
            } else if (keyword == "MARKBOOKS") {
                std::string path;
                ok = cmdMarkbooks(io, path, error);
                if (ok) appendBoth(io, formatMarkbook(path));
            } else {
                appendBoth(io, formatMarksheets(sheets));
            }
        } else if (keyword == "PRINT" || keyword == "LEN") {
            Marksheet* sheet = findMarksheet(sheets, argument);
            if (!sheet) {
                ok = false;
                error = "marksheet not found or missing name: " + argument;
            } else if (keyword == "PRINT") {
                appendFormattedLines(io.screenLines, formatScreen(*sheet));
                appendFormattedLines(io.fileLines, formatFile(*sheet));
            } else {
                appendBoth(io, formatCount(*sheet));
            }
        }

        if (!ok) appendBoth(io, formatError(error));
        return ok;
    }
    appendBoth(io, formatError("unknown command!"));
    return false;
}

// Pre: source lines were successfully loaded by openInputFile.
// Post: complete commands execute in order; an unfinished tail is reported.
bool interpret(IoContext& io, std::vector<Marksheet>& sheets)
{
    std::string pending;
    bool inQuotes = false;
    bool escaped = false;
    bool hadError = false;

    for (const std::string& line : io.inputLines) {
        //getline removes line breaks. Restore one so multiline commands
        //and quoted line breaks are not accidentally joined together.
        for (char ch : line + '\n') {
            if (escaped) {
                pending += ch;
                escaped = false;
                continue;
            }
            if (inQuotes && ch == '\\') {
                pending += ch;
                escaped = true;
                continue;
            }
            if (ch == '"') inQuotes = !inQuotes;
            if (ch == ';' && !inQuotes) {
                std::string instruction = trim(pending);
                if (!instruction.empty() && !inspectInstruction(instruction, sheets, io))
                    hadError = true;
                pending.clear();
            } else {
                pending += ch;
            }
        }
    }

    if (escaped || inQuotes || !trim(pending).empty()) {
        appendBoth(io, formatError("unfinished instruction or unmatched quote!"));
        hadError = true;
    }
    return !hadError;
}

int main()
{
    IoContext io;
    //keep the active .ms file beside the program (or configure this path before compiling during testing).
    io.inputPath = "test.ms";
    std::string error;
    if (!openInputFile(io.inputPath, io.inputLines, error)) {
        std::cerr << formatError(error);
        return 1;
    }

    std::vector<Marksheet> sheets;
    bool ok = interpret(io, sheets);

    //flush the complete transcript once, even when a command failed
    //if CREATE FILE was never successful, the run is screen-only
    if (io.outputReady && !writeOutputFile(io.outputPath, io.fileLines, error)) {
        appendFormattedLines(io.screenLines, formatError(error));
        ok = false;
    }
    outputToScreen(io);
    return ok ? 0 : 1;
}
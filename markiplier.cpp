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
#ifndef DISPLAY_H
#define DISPLAY_H

#include <string>
#include <vector>
#include "storage_operations.h"



std::string joinComma(const std::vector<std::string>& values)
{
    std::string line;
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i > 0) line += ",";
        line += values[i];
    }
    return line;
}

// Screen version: column letters and row numbers
std::string formatScreen(const Marksheet& sheet)
{
    std::string text = "-";
    for (std::size_t c = 0; c < sheet.columnNames.size(); ++c) {
        text += ",";
        text += static_cast<char>('A' + c);
    }
    text += "\n0," + joinComma(sheet.columnNames) + "\n";

    for (std::size_t r = 0; r < sheet.rows.size(); ++r)
        text += std::to_string(r + 1) + "," + joinComma(sheet.rows[r]) + "\n";
    return text;
}

// File version: plain CSV
std::string formatFile(const Marksheet& sheet)
{
    std::string text = joinComma(sheet.columnNames) + "\n";
    for (const std::vector<std::string>& row : sheet.rows)
        text += joinComma(row) + "\n";
    return text;
}

// > COMMAND;
std::string formatEcho(const std::string& instruction)
{
    return "> " + instruction + ";\n";
}

// MARKBOOKS: prints C:\\markbooks\\<file name>
std::string formatMarkbook(const std::string& fileName)
{
    return "C:\\\\markbooks\\\\" + fileName + "\n";
}

// MARKSHEETS: one name per line
std::string formatMarksheets(const std::vector<Marksheet>& sheets)
{
    std::string text;
    for (const Marksheet& sheet : sheets) text += sheet.name + "\n";
    return text;
}

// LEN: number of student rows
std::string formatCount(const Marksheet& sheet)
{
    return std::to_string(sheet.rows.size()) + "\n";
}

std::string formatError(const std::string& message)
{
    return "Error: " + message + "\n";
}

// Extra: table with lined-up columns(ONLY NEED TO SHOW ON SCREEN OUTPUT, NOT FILE OUTPUT), probably not necessary
std::string formatTable(const Marksheet& sheet)
{
    std::vector<std::size_t> width;

    // find the longest text in each column
    for (std::size_t c = 0; c < sheet.columnNames.size(); ++c) {
        std::size_t longest = sheet.columnNames[c].size();
        for (const std::vector<std::string>& row : sheet.rows)
            if (row[c].size() > longest) longest = row[c].size();
        width.push_back(longest + 2);
    }

    std::string text;
    for (std::size_t c = 0; c < width.size(); ++c)
        text += sheet.columnNames[c]
              + std::string(width[c] - sheet.columnNames[c].size(), ' ');
    text += "\n";

    for (const std::vector<std::string>& row : sheet.rows) {
        for (std::size_t c = 0; c < width.size(); ++c)
            text += row[c] + std::string(width[c] - row[c].size(), ' ');
        text += "\n";
    }
    return text;
}

#endif

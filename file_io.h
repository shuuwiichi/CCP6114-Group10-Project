#ifndef FILE_IO_H
#define FILE_IO_H

#include <fstream>
#include <iostream>
#include <string>
#include <sstream>
#include <vector>

struct IoContext {
    std::string inputPath;
    std::string outputPath;
    std::vector<std::string> inputLines;
    std::vector<std::string> screenLines;
    std::vector<std::string> fileLines;
    bool outputReady = false;
};

// Append a formatter's multiline result to a destination buffer.
// Each entry is one physical output line, without its line ending.
inline void appendFormattedLines(std::vector<std::string>& lines,
                                 const std::string& formatted) {
    std::istringstream input(formatted);
    std::string line;
    while (std::getline(input, line)) lines.push_back(line);
}

inline void appendBoth(IoContext& ctx, const std::string& formatted) {
    appendFormattedLines(ctx.screenLines, formatted);
    appendFormattedLines(ctx.fileLines, formatted);
}

inline bool openInputFile(const std::string& inputPath,
                          std::vector<std::string>& outLines,
                          std::string& errorMessage) {
    errorMessage.clear();
    outLines.clear();
    std::ifstream in(inputPath);
    if (!in.is_open()) {
        errorMessage = "Could not open input file: " + inputPath;
        return false;
    }

    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        outLines.push_back(line);
    }

    if (in.bad()) {
        errorMessage = "Failed while reading input file: " + inputPath;
        return false;
    }

    return true;
}

inline bool createOutputFile(const std::string& outputPath, std::string& errorMessage) {
    errorMessage.clear();
    if (outputPath.empty()) {
        errorMessage = "Output filename cannot be empty.";
        return false;
    }

    std::ofstream out(outputPath, std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        errorMessage = "Could not create output file: " + outputPath;
        return false;
    }

    out.close();
    if (!out) {
        errorMessage = "Could not close output file: " + outputPath;
        return false;
    }
    return true;
}

inline bool writeOutputFile(const std::string& outputPath,
                            const std::vector<std::string>& fileLines,
                            std::string& errorMessage) {
    errorMessage.clear();
    if (outputPath.empty()) {
        errorMessage = "No output file specified.";
        return false;
    }

    std::ofstream out(outputPath, std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        errorMessage = "Could not open output file for writing: " + outputPath;
        return false;
    }

    for (const std::string& line : fileLines) {
        out << line << '\n';
    }

    out.close(); // detects failures that occur while flushing buffered data
    if (!out) {
        errorMessage = "I/O error while writing to: " + outputPath;
        return false;
    }

    return true;
}

// Pre: filename has been checked by the interpreter.
// Post: on success exactly one output file is active; on failure state is unchanged.
inline bool cmdCreateFile(IoContext& ctx,
                          const std::string& filename,
                          std::string& errorMessage) {
    errorMessage.clear();
    if (ctx.outputReady) {
        errorMessage = "only one output file is supported";
        return false;
    }
    if (!createOutputFile(filename, errorMessage)) return false;
    ctx.outputPath = filename;
    ctx.outputReady = true;
    return true;
}

// Return the configured input path rather than inventing a directory.
// Formatting and echoing happen in display.h and markiplier.cpp.
inline bool cmdMarkbooks(const IoContext& ctx, std::string& location,
                         std::string& errorMessage) {
    errorMessage.clear();
    if (ctx.inputPath.empty()) {
        errorMessage = "No active markbook loaded.";
        return false;
    }
    location = ctx.inputPath;
    return true;
}

inline void outputToScreen(const IoContext& ctx) {
    for (const std::string& line : ctx.screenLines) {
        std::cout << line << '\n';
    }
}

#endif // FILE_IO_H

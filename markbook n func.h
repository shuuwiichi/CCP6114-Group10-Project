#ifndef FILE_IO_H
#define FILE_IO_H

#include <fstream>
#include <iostream>
#include <string>
#include <vector>

struct IoContext {
    std::string inputPath;
    std::string outputPath;
    std::vector<std::string> inputLines;
    std::vector<std::string> screenLines;
    std::vector<std::string> fileLines;
    bool outputReady = false;
};

inline std::string normalizeDisplayPath(const std::string& path) {
    std::string result = path;
    for (char& ch : result) {
        if (ch == '/') {
            ch = '\\';
        }
    }
    return result;
}

inline bool openInputFile(const std::string& inputPath,
                          std::vector<std::string>& outLines,
                          std::string& errorMessage) {
    std::ifstream in(inputPath);
    if (!in.is_open()) {
        errorMessage = "Error: Could not open input file: " + inputPath;
        return false;
    }

    outLines.clear();
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        outLines.push_back(line);
    }

    if (in.bad()) {
        errorMessage = "Error: Failed while reading input file: " + inputPath;
        return false;
    }

    return true;
}

inline bool createOutputFile(const std::string& outputPath, std::string& errorMessage) {
    if (outputPath.empty()) {
        errorMessage = "Error: Output filename cannot be empty.";
        return false;
    }

    std::ofstream out(outputPath, std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        errorMessage = "Error: Could not create output file: " + outputPath;
        return false;
    }

    return true;
}

inline bool writeOutputFile(const std::string& outputPath,
                            const std::vector<std::string>& fileLines,
                            std::string& errorMessage) {
    if (outputPath.empty()) {
        errorMessage = "Error: No output file specified.";
        return false;
    }

    std::ofstream out(outputPath, std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        errorMessage = "Error: Could not open output file for writing: " + outputPath;
        return false;
    }

    for (const std::string& line : fileLines) {
        out << line << '\n';
    }

    if (!out.good()) {
        errorMessage = "Error: I/O error while writing to: " + outputPath;
        return false;
    }

    return true;
}

inline bool cmdCreateFile(IoContext& ctx,
                          const std::string& filename,
                          const std::string& rawCommand,
                          std::string& errorMessage) {
    ctx.screenLines.push_back("> " + rawCommand);
    ctx.fileLines.push_back("> " + rawCommand);

    if (!createOutputFile(filename, errorMessage)) {
        ctx.screenLines.push_back(errorMessage);
        ctx.outputReady = false;
        return false;
    }

    ctx.outputPath = filename;
    ctx.outputReady = true;
    return true;
}

inline void cmdMarkbooks(IoContext& ctx, const std::string& rawCommand) {
    ctx.screenLines.push_back("> " + rawCommand);
    ctx.fileLines.push_back("> " + rawCommand);

    const std::string location = ctx.inputPath.empty()
        ? "Error: No active markbook loaded."
        : normalizeDisplayPath(ctx.inputPath);

    ctx.screenLines.push_back(location);
    ctx.fileLines.push_back(location);
}

inline void outputToScreen(const IoContext& ctx) {
    for (const std::string& line : ctx.screenLines) {
        std::cout << line << '\n';
    }
}

#endif // FILE_IO_H

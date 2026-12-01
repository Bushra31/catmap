#pragma once
#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <mutex>
#include <filesystem>
#include <stdexcept>
#include "Accounts.h"
#include "Cats.h"
#include "Feeding.h"
#include "Community.h"

// Splits "FEED|42|7|1795392000" into {"FEED", "42", "7", "1795392000"}.
// Also drops a trailing \r, so files saved on Windows still read on Linux.
inline std::vector<std::string> splitFields(std::string line) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    std::vector<std::string> fields;
    std::string current;
    for (char c : line) {
        if (c == '|') { fields.push_back(current); current.clear(); }
        else current += c;
    }
    fields.push_back(current);
    return fields;
}

class Store {
public:
    std::mutex lock;          // only one request changes data at a time
    Accounts accounts;        // Bushra
    Cats cats;                // Minahil
    Feeding feeding;          // Bushra
    Community community;      // Ukasha

    // Run once at startup: make sure the folders exist, copy the seed file in
    // on the very first run, then rebuild everything from the log.
    void start() {
        std::filesystem::create_directories("data/photos");
        if (!std::filesystem::exists(logPath) && std::filesystem::exists(seedPath))
            std::filesystem::copy_file(seedPath, logPath);
        replay();
    }

    // Every change goes through here: write it to the file first, then apply it.
    void record(const std::string& line) {
        std::ofstream log(logPath, std::ios::app);
        if (!log) throw std::runtime_error("cannot open " + logPath);
        log << line << '\n';
        log.close();
        apply(line);
    }

    int linesReplayed() const { return replayed; }

private:
    const std::string logPath = "data/events.log";
    const std::string seedPath = "seed/events.seed";
    int replayed = 0;

    void replay() {
        std::ifstream log(logPath);
        std::string line;
        int lineNumber = 0;
        while (std::getline(log, line)) {
            lineNumber++;
            if (line.empty() || line[0] == '#') continue;   // blank lines and comments
            try {
                apply(line);
                replayed++;
            }
            catch (const std::exception& e) {
                std::cerr << "Skipped bad log line " << lineNumber << ": " << e.what() << "\n";
            }
        }
    }

    void apply(const std::string& line) {
        std::vector<std::string> f = splitFields(line);
        if (accounts.apply(f)) return;
        if (cats.apply(f)) return;
        if (feeding.apply(f)) return;
        community.apply(f);
    }
};
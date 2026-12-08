#pragma once
#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <mutex>
#include <filesystem>
#include <stdexcept>
#include "Accounts.h"
#include "CampusMap.h"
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
    Accounts accounts;        // nicknames, admins, places and walkways
    CampusMap campusMap;      // where each place sits on map.svg (SPOT lines)
    Cats cats;                // cats, sightings, photos taken down
    Feeding feeding;          // feedings and feeding photos
    Community community;      // traits and badges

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
        int unused = 0, firstUnused = 0;
        while (std::getline(log, line)) {
            lineNumber++;
            if (!line.empty() && line.back() == '\r') line.pop_back();   // windows line endings
            if (line.empty() || line[0] == '#') continue;   // blank lines and comments
            try {
                if (!apply(line) && unused++ == 0) firstUnused = lineNumber;
                replayed++;
            }
            catch (const std::exception& e) {
                // the line itself too, cause e.what() can be as short as "stoi"
                std::cerr << "Skipped bad log line " << lineNumber << " (" << line << "): " << e.what() << "\n";
            }
        }
        // normal while a module's still a placeholder. after that it usually means a typo in a line
        if (unused > 0)
            std::cerr << unused << " log lines aren't used by any module yet (the first is line " << firstUnused << ")\n";
    }

    // every module sees every line and picks out its own kinds. one line can matter to
    // more than one module (a FEED is on the cat's page, in the hunger and in the activity feed),
    // so nobody gets to stop the others seeing it. true if at least one module used it
    bool apply(const std::string& line) {
        std::vector<std::string> f = splitFields(line);
        bool used = false;
        if (accounts.apply(f)) used = true;
        if (campusMap.apply(f)) used = true;
        if (cats.apply(f)) used = true;
        if (feeding.apply(f)) used = true;
        if (community.apply(f)) used = true;
        return used;
    }
};

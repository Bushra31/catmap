#pragma once
#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <filesystem>
#include <stdexcept>
#include "Accounts.h"
#include "CampusMap.h"
#include "Cats.h"
#include "Feeding.h"
#include "Community.h"

const std::string LOG_PATH="data/events.log";
const std::string SEED_PATH="seed/events.seed";

// the event log. every change in CatMap is one line in data/events.log, like
//   FEED|42|7|1795392000
// when the server starts it reads the file from the top and hands every line to every module,
// so all the data gets built again from scratch. there's no database, just this file
class Store {
public:
    Accounts accounts;     // places, walkways, nicknames and admins
    CampusMap campusMap;   // where each place sits on map.svg (SPOT lines)
    Cats cats;             // cats, sightings, photos taken down
    Feeding feeding;       // feedings, hunger, eating photos, activity feed
    Community community;   // traits and badges

private:
    int replayed=0;        // how many lines the last start() read

public:
    // splits "FEED|42|7|1795392000" into "FEED", "42", "7", "1795392000"
    std::vector<std::string> splitLine(std::string line) {
        std::vector<std::string> fields;
        std::string current="";
        for (int i=0; i<(int)line.size(); i++) {
            if (line[i]=='|') {
                fields.push_back(current);
                current="";
            }
            else {
                current=current+line[i];
            }
        }
        fields.push_back(current);
        return fields;
    }

    // run once when the server starts: make the folders, copy the seed in the
    // very first time, then build everything again from the log
    void start() {
        std::filesystem::create_directories("data/photos");
        if (!std::filesystem::exists(LOG_PATH)&&std::filesystem::exists(SEED_PATH)) {
            std::filesystem::copy_file(SEED_PATH,LOG_PATH);
        }
        replay();
    }

    // every change goes through here: write it in the file first, then apply it
    void record(std::string line) {
        std::ofstream log(LOG_PATH,std::ios::app);
        if (!log) {
            throw std::runtime_error("cannot open "+LOG_PATH);
        }
        log<<line<<"\n";
        log.close();
        apply(line);
    }

    int linesReplayed() {
        return replayed;
    }

private:
    void replay() {
        std::ifstream log(LOG_PATH);
        std::string line;
        int lineNumber=0;
        int unused=0;          // lines no module wanted
        int firstUnused=0;
        while (std::getline(log,line)) {
            lineNumber++;
            if (line.size()>0&&line[line.size()-1]=='\r') {
                line.pop_back();   // files saved on windows end each line with \r too
            }
            if (line.size()==0||line[0]=='#') {
                continue;          // blank lines and comments
            }
            try {
                bool used=apply(line);
                if (!used) {
                    if (unused==0) {
                        firstUnused=lineNumber;
                    }
                    unused++;
                }
                replayed++;
            }
            catch (std::exception& e) {
                // the line goes in the message too, cause e.what() can be as short as "stoi"
                std::cerr<<"Skipped bad log line "<<lineNumber<<" ("<<line<<"): "<<e.what()<<"\n";
            }
        }
        // normal while a module is still a placeholder. after that it usually means a typo in a line
        if (unused>0) {
            std::cerr<<unused<<" log lines aren't used by any module yet (the first is line "<<firstUnused<<")\n";
        }
    }

    // every module sees every line and picks out its own kinds.
    // one line can matter to more than one module (a FEED is on the cat's page,
    // in its hunger and in the activity feed), so nobody stops the others seeing it.
    // true if at least one module used it
    bool apply(std::string line) {
        std::vector<std::string> f=splitLine(line);
        bool used=false;
        if (accounts.apply(f)) {
            used=true;
        }
        if (campusMap.apply(f)) {
            used=true;
        }
        if (cats.apply(f)) {
            used=true;
        }
        if (feeding.apply(f)) {
            used=true;
        }
        if (community.apply(f)) {
            used=true;
        }
        return used;
    }
};

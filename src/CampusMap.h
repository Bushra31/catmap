#pragma once
// where every place sits on templates/map.svg, read from the SPOT lines in the seed:
//   SPOT|zone id|x|y|w|h|angle|cat x|cat y
// x,y = the centre of the building. walking times are measured from here.
// w,h,angle = the area you can tap to say "I'm here": the building's size, turned by angle degrees like the drawing.
// cat x,y = a patch of grass next to it where that place's dot goes, so dots don't sit on any names.
// the names themselves are printed on map.svg. all numbers are map units: map.svg is 1200 wide and 1160 tall.

#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

struct Spot {
    int zoneId = 0;
    double x = 0, y = 0;        // centre of the building
    double w = 0, h = 0;        // tap area size
    double angle = 0;           // tap area turned by this many degrees (the two girls' hostels and the dining complex)
    double catX = 0, catY = 0;  // where its dot goes
};

// what the map page needs for one tap area, all in % of the picture
struct TapArea {
    double x = 0, y = 0, w = 0, h = 0, angle = 0;
};

class CampusMap {
public:
    static constexpr double kWidth = 1200, kHeight = 1160;  // size of map.svg
    static constexpr int kMaxZones = 100;                   // zone ids are small numbers we pick, so id = array index

    // walking speed on the map. paths bend, so straight lines get x1.25.
    // RML to the Fresh building is ~415 units in a straight line and it's a 5 min walk (timed it),
    // 415 x 1.25 / 5 = ~104 units a minute
    static constexpr double kBends = 1.25, kUnitsPerMinute = 104;

    // handles SPOT lines, false for anything else
    bool apply(const std::vector<std::string>& f) {
        if (f.empty() || f[0] != "SPOT") return false;
        if (f.size() != 9) throw std::runtime_error("SPOT line needs 9 fields");
        int id = std::stoi(f[1]);
        if (id < 0 || id >= kMaxZones) throw std::runtime_error("SPOT zone id is too big");

        Spot& s = spots[id];
        s.zoneId = id;
        s.x = std::stod(f[2]);
        s.y = std::stod(f[3]);
        s.w = std::stod(f[4]);
        s.h = std::stod(f[5]);
        s.angle = std::stod(f[6]);
        s.catX = std::stod(f[7]);
        s.catY = std::stod(f[8]);
        known[id] = true;
        return true;
    }

    // nullptr if that zone never got a SPOT line
    const Spot* find(int zoneId) const {
        if (zoneId < 0 || zoneId >= kMaxZones || !known[zoneId]) return nullptr;
        return &spots[zoneId];
    }

    // walking minutes between two places, straight off the map. never less than 1.
    // the minutes on the PATH lines in the seed came out of this
    int walkMinutes(int a, int b) const {
        const Spot* A = find(a);
        const Spot* B = find(b);
        if (!A || !B) throw std::runtime_error("walkMinutes: zone has no SPOT line");
        double dx = A->x - B->x, dy = A->y - B->y;
        double straight = std::sqrt(dx * dx + dy * dy);
        int mins = (int)std::lround(straight * kBends / kUnitsPerMinute);
        return mins < 1 ? 1 : mins;
    }

    // the screens place things in % of the picture, so they stay put on any screen size
    static double percentX(double x) { return x / kWidth * 100.0; }
    static double percentY(double y) { return y / kHeight * 100.0; }

    // the tap area for a place, in %. false if it has no SPOT line
    bool tapArea(int zoneId, TapArea& out) const {
        const Spot* s = find(zoneId);
        if (!s) return false;
        out.x = percentX(s->x);
        out.y = percentY(s->y);
        out.w = percentX(s->w);
        out.h = percentY(s->h);
        out.angle = s->angle;
        return true;
    }

    // where a place's dot goes on the map, in %. one dot per place, however many cats are there:
    // the page shows a cat face for one cat or the count for more. false if it has no SPOT line
    bool dotAt(int zoneId, double& outX, double& outY) const {
        const Spot* s = find(zoneId);
        if (!s) return false;
        outX = percentX(s->catX);
        outY = percentY(s->catY);
        return true;
    }

private:
    Spot spots[kMaxZones];
    bool known[kMaxZones] = {};
};

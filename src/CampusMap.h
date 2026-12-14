#pragma once
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

// where every place sits on templates/map.svg, read from the SPOT lines in the seed:
//   SPOT|zone id|x|y|w|h|angle|cat x|cat y
// x,y = the middle of the building. walking times are measured from here.
// w,h,angle = the bit you tap to say "I'm here", the building's size turned by angle degrees like the drawing.
// cat x,y = a patch of grass next to it where that place's dot goes, so dots don't sit on the names.
// all the numbers are map units. map.svg is 1200 wide and 1160 tall

const double MAP_WIDTH=1200;
const double MAP_HEIGHT=1160;
const int MAX_ZONES=100;          // zone ids are small numbers we pick, so the id is the array index

// walking speed on the map. walkways bend, so a straight line gets x1.25.
// RML to Fresh is about 415 units in a straight line and it's a 5 min walk (timed it),
// 415 x 1.25 / 5 = about 104 units a minute
const double BENDS=1.25;
const double UNITS_PER_MINUTE=104;

struct Spot {
    int zoneId=0;
    double x=0;          // middle of the building
    double y=0;
    double w=0;          // size of the tap area
    double h=0;
    double angle=0;      // tap area turned by this many degrees (the girls' hostels and the dining complex)
    double catX=0;       // where its dot goes
    double catY=0;
};

// what the map page needs for one tap area, all in % of the picture
struct TapArea {
    double x=0;
    double y=0;
    double w=0;
    double h=0;
    double angle=0;
};

class CampusMap {
private:
    Spot spots[MAX_ZONES];
    bool known[MAX_ZONES];   // known[id] = true once that place has a SPOT line

public:
    CampusMap() {
        for (int i=0; i<MAX_ZONES; i++) {
            known[i]=false;
        }
    }

    // handles SPOT lines, false for anything else
    bool apply(std::vector<std::string> f) {
        if (f.size()==0||f[0]!="SPOT") {
            return false;
        }
        if (f.size()!=9) {
            throw std::runtime_error("SPOT line needs 9 fields");
        }
        int id=std::stoi(f[1]);
        if (id<0||id>=MAX_ZONES) {
            throw std::runtime_error("SPOT zone id is too big");
        }
        spots[id].zoneId=id;
        spots[id].x=std::stod(f[2]);
        spots[id].y=std::stod(f[3]);
        spots[id].w=std::stod(f[4]);
        spots[id].h=std::stod(f[5]);
        spots[id].angle=std::stod(f[6]);
        spots[id].catX=std::stod(f[7]);
        spots[id].catY=std::stod(f[8]);
        known[id]=true;
        return true;
    }

    // nullptr if that place never got a SPOT line
    Spot* find(int zoneId) {
        if (zoneId<0||zoneId>=MAX_ZONES) {
            return nullptr;
        }
        if (!known[zoneId]) {
            return nullptr;
        }
        return &spots[zoneId];
    }

    // walking minutes between two places, straight off the map, never less than 1.
    // the minutes on the PATH lines in the seed came out of this
    int walkMinutes(int a,int b) {
        Spot* first=find(a);
        Spot* second=find(b);
        if (first==nullptr||second==nullptr) {
            throw std::runtime_error("walkMinutes: zone has no SPOT line");
        }
        double dx=first->x-second->x;
        double dy=first->y-second->y;
        double straight=sqrt(dx*dx+dy*dy);   // pythagoras
        double exact=straight*BENDS/UNITS_PER_MINUTE;
        int minutes=(int)(exact+0.5);           // round to the nearest minute
        if (minutes<1) {
            minutes=1;
        }
        return minutes;
    }

    // the screens put things in % of the picture, so they stay put on any screen size
    double percentX(double x) {
        return x/MAP_WIDTH*100.0;
    }

    double percentY(double y) {
        return y/MAP_HEIGHT*100.0;
    }

    // the tap area for a place, in %. false if it has no SPOT line
    bool tapArea(int zoneId,TapArea& out) {
        Spot* s=find(zoneId);
        if (s==nullptr) {
            return false;
        }
        out.x=percentX(s->x);
        out.y=percentY(s->y);
        out.w=percentX(s->w);
        out.h=percentY(s->h);
        out.angle=s->angle;
        return true;
    }

    // where a place's dot goes, in %. there's one dot per place however many cats are there:
    // the page shows a cat face for one cat or the count for more. false if it has no SPOT line
    bool dotAt(int zoneId,double& outX,double& outY) {
        Spot* s=find(zoneId);
        if (s==nullptr) {
            return false;
        }
        outX=percentX(s->catX);
        outY=percentY(s->catY);
        return true;
    }
};

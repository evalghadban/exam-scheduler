#pragma once
#include <iostream>
#include <string>
#include "json.hpp"
using namespace std;
using json = nlohmann::json;

class Exam {
public:
    int id;
    string courseCode;   // which course this exam is for
    string officialSlot; // the real university time, e.g. "Tue 15-Dec 17:00-19:00"
    int slot = -1;       // our assigned slot, -1 means not scheduled yet

    void print() {
        cout << "Exam " << id << " | Course: " << courseCode
             << " | Official time: " << officialSlot;
        if (slot == -1) {
            cout << " | Our slot: not scheduled";
        } else {
            cout << " | Our slot: " << slot + 1;
        }
        cout << endl;
    }

    // the slot is saved in timetable.json, not here
    json toJson() const {
        json j;
        j["id"] = id;
        j["courseCode"] = courseCode;
        j["officialSlot"] = officialSlot;
        return j;
    }

    void fromJson(json j) {
        id = j["id"];
        courseCode = j["courseCode"];
        officialSlot = j["officialSlot"];
        slot = -1;
    }
};

#pragma once
#include <iostream>
#include <string>
#include <vector>
#include "json.hpp"
using namespace std;
using json = nlohmann::json;

class Student {
public:
    int id;
    string name;
    vector<string> courses; // course codes the student is registered in

    bool takesCourse(string code) const {
        for (int i = 0; i < courses.size(); i++) {
            if (courses[i] == code) {
                return true;
            }
        }
        return false;
    }

    void print() {
        cout << id << " - " << name << " | Courses: ";
        for (int i = 0; i < courses.size(); i++) {
            cout << courses[i] << " ";
        }
        cout << endl;
    }

    json toJson() const {
        json j;
        j["id"] = id;
        j["name"] = name;
        j["courses"] = courses;
        return j;
    }

    void fromJson(json j) {
        id = j["id"];
        name = j["name"];
        courses = j["courses"].get<vector<string>>();
    }
};

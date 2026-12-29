#pragma once
#include <iostream>
#include <string>
#include "json.hpp"
using namespace std;
using json = nlohmann::json;

class Course {
public:
    string code; // e.g. "CS101"
    string name;

    void print() {
        cout << code << " - " << name << endl;
    }

    json toJson() const {
        json j;
        j["code"] = code;
        j["name"] = name;
        return j;
    }

    void fromJson(json j) {
        code = j["code"];
        name = j["name"];
    }
};

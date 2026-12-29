#pragma once

// Shared persistence and validation for the console and GUI applications.
// Kept separate so both interfaces follow exactly the same JSON rules.

#include <cstdio>
#include <fstream>
#include <set>
#include <utility>
#include <stdexcept>
#include <string>
#include <vector>
#include "json.hpp"
#include "Student.h"
#include "Course.h"
#include "Exam.h"
#include "Scheduler.h"

namespace ProjectData {
using json = nlohmann::json;

enum class LoadResult { Loaded, MissingAll, Error };

inline bool fileExists(const std::string& path) {
    std::ifstream f(path);
    return f.good();
}

inline bool writeJson(const std::string& path, const json& j, std::string& error) {
    // Write into a temporary file, then replace the destination after a good write.
    const std::string temp = path + ".tmp";
    {
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        if (!out) {
            error = "Cannot write " + temp;
            return false;
        }
        out << j.dump(4) << '\n';
        out.flush();
        if (!out.good()) {
            error = "Failed writing " + temp;
            return false;
        }
    }
    // Keep a temporary backup until the new file is successfully in place.
    // Windows cannot rename over an existing destination.
    const std::string backup = path + ".previous";
    const bool oldExists = fileExists(path);
    if (oldExists) {
        std::remove(backup.c_str());
        if (std::rename(path.c_str(), backup.c_str()) != 0) {
            error = "Cannot prepare replacement for " + path;
            return false;
        }
    }
    if (std::rename(temp.c_str(), path.c_str()) != 0) {
        if (oldExists) std::rename(backup.c_str(), path.c_str());
        error = "Cannot rename " + temp + " to " + path;
        return false;
    }
    if (oldExists) std::remove(backup.c_str());
    return true;
}

inline json makeTimetableJson(const std::vector<Exam>& exams, Scheduler& scheduler) {
    json jt = json::array();
    for (const auto& exam : exams) {
        if (exam.slot == -1) continue;
        jt.push_back({{"examId", exam.id}, {"course", exam.courseCode},
                      {"slot", exam.slot}, {"time", scheduler.slotName(exam.slot)}});
    }
    return jt;
}

inline bool saveTimetable(const std::vector<Exam>& exams, Scheduler& scheduler,
                          std::string& error) {
    return writeJson("timetable.json", makeTimetableJson(exams, scheduler), error);
}

inline bool saveAll(const std::vector<Student>& students, const std::vector<Course>& courses,
                    const std::vector<Exam>& exams, Scheduler& scheduler, std::string& error) {
    json js = json::array();
    json jc = json::array();
    json je = json::array();
    for (const auto& s : students) js.push_back(s.toJson());
    for (const auto& c : courses) jc.push_back(c.toJson());
    for (const auto& e : exams) je.push_back(e.toJson());
    // Both interfaces use this function. Always save inputs along with the schedule.
    if (!writeJson("students.json", js, error)) return false;
    if (!writeJson("courses.json", jc, error)) return false;
    if (!writeJson("exams.json", je, error)) return false;
    return saveTimetable(exams, scheduler, error);
}

inline bool hasTimetable(const std::vector<Exam>& exams) {
    if (exams.empty()) return false;
    for (const auto& e : exams) if (e.slot < 0) return false;
    return true;
}

inline bool invalidateTimetable(std::vector<Exam>& exams, Scheduler& scheduler,
                                std::string& error) {
    for (auto& e : exams) e.slot = -1;
    scheduler.lastOrder = "";
    // This also invalidates the saved result, so reopening cannot restore old slots.
    return saveTimetable(exams, scheduler, error);
}

inline json readJson(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Could not open " + path);
    json j;
    in >> j;
    if (!j.is_array()) throw std::runtime_error(path + " must contain a JSON array");
    return j;
}

inline void validateInput(const std::vector<Student>& students,
                          const std::vector<Course>& courses,
                          const std::vector<Exam>& exams,
                          Scheduler& scheduler) {
    std::set<std::string> courseCodes;
    for (const auto& c : courses) {
        if (c.code.empty() || c.name.empty() || !courseCodes.insert(c.code).second)
            throw std::runtime_error("Invalid/duplicate course code or name in courses.json");
    }
    std::set<int> studentIds;
    for (const auto& s : students) {
        if (s.id <= 0 || s.name.empty() || !studentIds.insert(s.id).second)
            throw std::runtime_error("Invalid/duplicate student ID or name in students.json");
        std::set<std::string> registrations;
        for (const auto& code : s.courses) {
            if (!courseCodes.count(code) || !registrations.insert(code).second)
                throw std::runtime_error("Unknown/duplicate course registration in students.json");
        }
    }
    std::set<int> examIds;
    std::set<std::string> examinedCourses;
    std::set<std::string> validTimes;
    for (const auto& time : scheduler.allTimes()) validTimes.insert(time);
    for (const auto& e : exams) {
        if (e.id <= 0 || !examIds.insert(e.id).second)
            throw std::runtime_error("Invalid/duplicate exam ID in exams.json");
        if (!courseCodes.count(e.courseCode) || !examinedCourses.insert(e.courseCode).second)
            throw std::runtime_error("Unknown course or multiple exams per course in exams.json");
        if (!validTimes.count(e.officialSlot))
            throw std::runtime_error("Invalid official exam time in exams.json");
    }
}

inline bool restoreTimetable(const json& jt, std::vector<Exam>& exams,
                             const std::vector<Student>& students,
                             Scheduler& scheduler, std::string& warning) {
    if (jt.empty()) return true;
    if (jt.size() != exams.size()) {
        warning = "Saved timetable has a different number of exams; regenerate it.";
        return false;
    }
    std::set<int> seen;
    std::vector<int> slots(exams.size(), -1);
    try {
        for (const auto& t : jt) {
            const int id = t.at("examId").get<int>();
            const int slot = t.at("slot").get<int>();
            const std::string course = t.at("course").get<std::string>();
            const std::string time = t.at("time").get<std::string>();
            int index = -1;
            for (int i = 0; i < static_cast<int>(exams.size()); i++)
                if (exams[i].id == id) index = i;
            if (index == -1 || !seen.insert(id).second || slot < 0 || slot > 100000 ||
                exams[index].courseCode != course || scheduler.slotName(slot) != time) {
                warning = "Saved timetable does not match exam data; regenerate it.";
                return false;
            }
            slots[index] = slot;
        }
        // Recheck the conflict rule instead of trusting a previously saved coloring.
        for (int a = 0; a < static_cast<int>(exams.size()); a++) {
            for (int b = a + 1; b < static_cast<int>(exams.size()); b++) {
                if (slots[a] != slots[b]) continue;
                for (const auto& student : students) {
                    if (student.takesCourse(exams[a].courseCode) &&
                        student.takesCourse(exams[b].courseCode)) {
                        warning = "Saved timetable contains a conflict; regenerate it.";
                        return false;
                    }
                }
            }
        }
    } catch (const json::exception&) {
        warning = "Saved timetable is malformed; regenerate it.";
        return false;
    }
    for (int i = 0; i < static_cast<int>(exams.size()); i++) exams[i].slot = slots[i];
    return true;
}

inline LoadResult loadAll(std::vector<Student>& students, std::vector<Course>& courses,
                          std::vector<Exam>& exams, Scheduler& scheduler,
                          std::string& notice) {
    const bool sf = fileExists("students.json");
    const bool cf = fileExists("courses.json");
    const bool ef = fileExists("exams.json");
    if (!sf && !cf && !ef) return LoadResult::MissingAll;
    if (!sf || !cf || !ef) {
        notice = "Some required JSON files are missing. Existing files were not overwritten.";
        return LoadResult::Error;
    }
    try {
        json js = readJson("students.json");
        json jc = readJson("courses.json");
        json je = readJson("exams.json");
        std::vector<Student> nextStudents;
        std::vector<Course> nextCourses;
        std::vector<Exam> nextExams;
        for (const auto& item : js) {
            Student s;
            s.fromJson(item);
            nextStudents.push_back(s);
        }
        for (const auto& item : jc) {
            Course c;
            c.fromJson(item);
            nextCourses.push_back(c);
        }
        for (const auto& item : je) {
            Exam e;
            e.fromJson(item);
            nextExams.push_back(e);
        }
        validateInput(nextStudents, nextCourses, nextExams, scheduler);
        if (fileExists("timetable.json")) {
            try {
                json jt = readJson("timetable.json");
                restoreTimetable(jt, nextExams, nextStudents, scheduler, notice);
            } catch (const std::exception& ex) {
                notice = std::string("Could not read timetable.json: ") + ex.what() +
                         ". Regenerate the timetable.";
            }
        }
        students = std::move(nextStudents);
        courses = std::move(nextCourses);
        exams = std::move(nextExams);
        return LoadResult::Loaded;
    } catch (const std::exception& ex) {
        notice = std::string("Could not load saved data: ") + ex.what() +
                 ". The original files were left untouched.";
        return LoadResult::Error;
    }
}
} // namespace ProjectData

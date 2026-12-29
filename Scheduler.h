#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include "Student.h"
#include "Exam.h"
#include "Graph.h"
using namespace std;

class Scheduler {
public:
    // LAU fixed exam period (Fall 2026 finals): two weeks, Monday to Friday,
    // 5 exam times per day, 2 hours each (taken from our real LAU exam schedules).
    // Change these two lists to match another exam period.
    vector<string> examDays  = {"Mon 07-Dec", "Tue 08-Dec", "Wed 09-Dec", "Thu 10-Dec", "Fri 11-Dec",
                                "Mon 14-Dec", "Tue 15-Dec", "Wed 16-Dec", "Thu 17-Dec", "Fri 18-Dec"};
    vector<string> examTimes = {"08:00-10:00", "10:15-12:15", "12:30-14:30", "14:45-16:45", "17:00-19:00"};

    string lastOrder = ""; // name of the order the system picked last time

    // total number of slots in the exam period
    int maxSlots() {
        return examDays.size() * examTimes.size();
    }

    // The slots are spread over the days so students don't get many exams in one day:
    // slot 0 = first day 08:00, slot 1 = second day 08:00, ... (one per day),
    // then slot 10 = first day 10:15, slot 11 = second day 10:15, ... and so on.
    // Two exams in the same slot never share a student, so as long as the timetable
    // needs at most one slot per exam day (10), no student has two exams on the same day.
    string slotName(int slot) {
        if (slot < 0) {
            return "not scheduled";
        }
        if (slot < maxSlots()) {
            int day = slot % examDays.size();
            int time = slot / examDays.size();
            return examDays[day] + " " + examTimes[time];
        }
        return "Outside exam period (slot " + to_string(slot + 1) + ")";
    }

    // true if at least one student takes both exams
    bool shareStudent(Exam a, Exam b, vector<Student>& students) {
        for (int i = 0; i < students.size(); i++) {
            if (students[i].takesCourse(a.courseCode) && students[i].takesCourse(b.courseCode)) {
                return true;
            }
        }
        return false;
    }

    // vertex i in the graph = exams[i]
    Graph buildGraph(vector<Exam>& exams, vector<Student>& students) {
        Graph g(exams.size());
        for (int i = 0; i < exams.size(); i++) {
            for (int j = i + 1; j < exams.size(); j++) {
                if (shareStudent(exams[i], exams[j], students)) {
                    g.addEdge(i, j);
                }
            }
        }
        return g;
    }

    // 1 = normal order, 2 = most conflicts first, 3 = random
    vector<int> makeOrder(Graph& g, int choice) {
        vector<int> order;
        for (int i = 0; i < g.n; i++) {
            order.push_back(i);
        }

        if (choice == 2) {
            // bubble sort: bigger degree goes first
            for (int i = 0; i < order.size(); i++) {
                for (int j = 0; j + 1 < order.size() - i; j++) {
                    if (g.degree(order[j]) < g.degree(order[j + 1])) {
                        swap(order[j], order[j + 1]);
                    }
                }
            }
        } else if (choice == 3) {
            // shuffle
            for (int i = order.size() - 1; i > 0; i--) {
                int j = rand() % (i + 1);
                swap(order[i], order[j]);
            }
        }
        return order;
    }

    int countSlots(vector<int> colors) {
        int maxColor = -1;
        for (int i = 0; i < colors.size(); i++) {
            if (colors[i] > maxColor) {
                maxColor = colors[i];
            }
        }
        return maxColor + 1;
    }

    string orderName(int choice) {
        if (choice == 1) return "Normal order";
        if (choice == 2) return "Most conflicts first";
        return "Random order";
    }

    // gives every exam a slot, returns the number of slots used.
    // The system picks the order itself: it tries normal order, most conflicts
    // first, and 20 random orders, and keeps the one that needs the fewest slots.
    int makeTimetable(vector<Exam>& exams, vector<Student>& students) {
        Graph g = buildGraph(exams, students);
        vector<int> bestColors;
        int bestSlots = -1;

        for (int choice = 1; choice <= 3; choice++) {
            int tries = 1;
            if (choice == 3) tries = 20;

            for (int t = 0; t < tries; t++) {
                vector<int> colors = g.greedyColoring(makeOrder(g, choice));
                int slots = countSlots(colors);
                if (bestSlots == -1 || slots < bestSlots) {
                    bestSlots = slots;
                    bestColors = colors;
                    lastOrder = orderName(choice);
                }
            }
        }

        for (int i = 0; i < exams.size(); i++) {
            exams[i].slot = bestColors[i];
        }
        return bestSlots;
    }

    // number of slots used by exams that already have a slot
    int countSlotsOf(vector<Exam>& exams) {
        int slots = 0;
        for (int i = 0; i < exams.size(); i++) {
            if (exams[i].slot + 1 > slots) slots = exams[i].slot + 1;
        }
        return slots;
    }

    // all the times in the exam period, in calendar order (Mon 08:00, Mon 11:00, ...).
    // Used so the official time is always typed in the same format as ours.
    vector<string> allTimes() {
        vector<string> list;
        for (int d = 0; d < examDays.size(); d++) {
            for (int t = 0; t < examTimes.size(); t++) {
                list.push_back(examDays[d] + " " + examTimes[t]);
            }
        }
        return list;
    }

    // true if the timetable does not fit in the fixed exam period
    bool tooManySlots(int slots) {
        return slots > maxSlots();
    }

    void showTimetable(vector<Exam>& exams) {
        int slots = 0;
        for (int i = 0; i < exams.size(); i++) {
            if (exams[i].slot + 1 > slots) {
                slots = exams[i].slot + 1;
            }
        }
        if (slots == 0) {
            cout << "No timetable yet. Make one first." << endl;
            return;
        }

        cout << "\n===== EXAM TIMETABLE =====" << endl;
        for (int s = 0; s < slots; s++) {
            cout << "Slot " << s + 1 << " (" << slotName(s) << "): ";
            for (int i = 0; i < exams.size(); i++) {
                if (exams[i].slot == s) {
                    cout << exams[i].courseCode << "  ";
                }
            }
            cout << endl;
        }
        cout << "Total time slots needed: " << slots << " (exam period has " << maxSlots() << ")" << endl;
        if (tooManySlots(slots)) {
            cout << "Warning: the exams do not fit in the exam period." << endl;
        }
    }

    void conflictReport(vector<Exam>& exams, vector<Student>& students) {
        cout << "\n===== CONFLICT REPORT =====" << endl;
        int count = 0;
        for (int i = 0; i < exams.size(); i++) {
            for (int j = i + 1; j < exams.size(); j++) {
                if (shareStudent(exams[i], exams[j], students)) {
                    count++;
                    cout << exams[i].courseCode << " <-> " << exams[j].courseCode << "  shared by: ";
                    for (int k = 0; k < students.size(); k++) {
                        if (students[k].takesCourse(exams[i].courseCode) &&
                            students[k].takesCourse(exams[j].courseCode)) {
                            cout << students[k].name << ", ";
                        }
                    }
                    cout << endl;
                }
            }
        }
        cout << "Total conflicts: " << count << endl;
    }

    // try the different orders and print how many slots each one needs
    void testOrders(vector<Exam>& exams, vector<Student>& students) {
        Graph g = buildGraph(exams, students);

        cout << "\n===== TESTING ORDERS =====" << endl;
        for (int choice = 1; choice <= 2; choice++) {
            vector<int> order = makeOrder(g, choice);
            vector<int> colors = g.greedyColoring(order);
            cout << orderName(choice) << ": " << countSlots(colors) << " slots" << endl;
        }

        int best = 1000, worst = 0;
        for (int t = 0; t < 10; t++) {
            vector<int> order = makeOrder(g, 3);
            int slots = countSlots(g.greedyColoring(order));
            if (slots < best) best = slots;
            if (slots > worst) worst = slots;
        }
        cout << "Random order (10 tries): best " << best << " slots, worst " << worst << " slots" << endl;
    }

    // show our slot next to the official slot, and check the official one for clashes
    void compareWithOfficial(vector<Exam>& exams, vector<Student>& students) {
        cout << "\n===== OUR TIMETABLE vs OFFICIAL =====" << endl;
        vector<string> officialUsed;
        int ourSlots = 0;

        for (int i = 0; i < exams.size(); i++) {
            cout << exams[i].courseCode << "\t Ours: " << slotName(exams[i].slot)
                 << "\t Official: " << exams[i].officialSlot << endl;

            if (exams[i].slot + 1 > ourSlots) {
                ourSlots = exams[i].slot + 1;
            }

            bool found = false;
            for (int k = 0; k < officialUsed.size(); k++) {
                if (officialUsed[k] == exams[i].officialSlot) {
                    found = true;
                }
            }
            if (!found) {
                officialUsed.push_back(exams[i].officialSlot);
            }
        }

        cout << "Our timetable uses " << ourSlots << " slots." << endl;
        cout << "Official timetable uses " << officialUsed.size() << " slots." << endl;

        // two conflicting exams at the same official time = clash
        int clashes = 0;
        for (int i = 0; i < exams.size(); i++) {
            for (int j = i + 1; j < exams.size(); j++) {
                if (exams[i].officialSlot == exams[j].officialSlot &&
                    shareStudent(exams[i], exams[j], students)) {
                    cout << "Official clash: " << exams[i].courseCode << " and "
                         << exams[j].courseCode << " are both at " << exams[i].officialSlot
                         << "  shared by: ";
                    for (int k = 0; k < students.size(); k++) {
                        if (students[k].takesCourse(exams[i].courseCode) &&
                            students[k].takesCourse(exams[j].courseCode)) {
                            cout << students[k].name << ", ";
                        }
                    }
                    cout << endl;
                    clashes++;
                }
            }
        }
        cout << "Clashes in official timetable: " << clashes << endl;
    }

    // ---------- personal component: the 3 group members ----------

    // fills "group" with the 3 members and "groupExams" with only the exams they take,
    // then makes the group's own timetable. Returns false if a member is not found.
    bool getGroup(vector<Exam>& exams, vector<Student>& students, int id1, int id2, int id3,
                  vector<Exam>& groupExams, vector<Student>& group) {
        group.clear();
        groupExams.clear();
        for (int i = 0; i < students.size(); i++) {
            if (students[i].id == id1 || students[i].id == id2 || students[i].id == id3) {
                group.push_back(students[i]);
            }
        }
        if (group.size() != 3) {
            cout << "Could not find all 3 students." << endl;
            return false;
        }

        for (int i = 0; i < exams.size(); i++) {
            for (int k = 0; k < group.size(); k++) {
                if (group[k].takesCourse(exams[i].courseCode)) {
                    groupExams.push_back(exams[i]);
                    break;
                }
            }
        }

        makeTimetable(groupExams, group);
        return true;
    }

    // what = 1 timetable, 2 conflict report, 3 compare with official, 4 test orders
    void groupReport(vector<Exam>& exams, vector<Student>& students, int id1, int id2, int id3, int what) {
        vector<Exam> groupExams;
        vector<Student> group;
        if (!getGroup(exams, students, id1, id2, id3, groupExams, group)) {
            return;
        }

        if (what == 1) {
            groupTimetable(groupExams, group);
        } else if (what == 2) {
            conflictReport(groupExams, group);
        } else if (what == 3) {
            compareWithOfficial(groupExams, group);
        } else if (what == 4) {
            testOrders(groupExams, group);
        }
    }

    // personal timetable of each group member
    void groupTimetable(vector<Exam>& groupExams, vector<Student>& group) {
        int slots = countSlotsOf(groupExams);

        cout << "\n===== GROUP TIMETABLE =====" << endl;
        for (int k = 0; k < group.size(); k++) {
            cout << group[k].name << ":" << endl;
            for (int i = 0; i < groupExams.size(); i++) {
                if (group[k].takesCourse(groupExams[i].courseCode)) {
                    cout << "   " << groupExams[i].courseCode << " -> " << slotName(groupExams[i].slot) << endl;
                }
            }
        }
        cout << "Slots needed for the group: " << slots << " (order picked by the system: " << lastOrder << ")" << endl;
    }
};

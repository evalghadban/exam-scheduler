#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <ctime>
#include <cstdlib>
#include "ProjectData.h"
#include "json.hpp"
#include "Student.h"
#include "Course.h"
#include "Exam.h"
#include "Graph.h"
#include "Scheduler.h"
using namespace std;
using json = nlohmann::json;

vector<Student> students;
vector<Course> courses;
vector<Exam> exams;
Scheduler scheduler;

// ---------- helpers ----------

// reads a number; if the user types letters, asks again
int readNumber() {
    int x;
    while (!(cin >> x)) {
        if (cin.eof()) {
            cout << "\nInput ended. Exiting; remember to Save changes next time.\n";
            std::exit(0);
        }
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "Please enter a number: ";
    }
    return x;
}

int findStudent(int id) {
    for (int i = 0; i < students.size(); i++) {
        if (students[i].id == id) return i;
    }
    return -1;
}

int findCourse(string code) {
    for (int i = 0; i < courses.size(); i++) {
        if (courses[i].code == code) return i;
    }
    return -1;
}

int findExam(int id) {
    for (int i = 0; i < exams.size(); i++) {
        if (exams[i].id == id) return i;
    }
    return -1;
}

// Scheduling-related changes must invalidate both the in-memory and saved timetable.
void invalidateSchedule() {
    string error;
    if (!ProjectData::invalidateTimetable(exams, scheduler, error))
        cerr << "Warning: could not clear saved timetable: " << error << endl;
    else
        cout << "Timetable is now out of date. Choose Make timetable again.\n";
}

// ---------- students ----------

void addStudent() {
    Student s;
    s.id = 1;
    for (int i = 0; i < students.size(); i++) {
        if (students[i].id >= s.id) s.id = students[i].id + 1;
    }
    cout << "Name: ";
    getline(cin >> ws, s.name);
    students.push_back(s);
    cout << "Student added with id " << s.id << endl;
}

void viewStudents() {
    cout << "\n--- Students ---" << endl;
    for (int i = 0; i < students.size(); i++) {
        students[i].print();
    }
}

void modifyStudent() {
    int id;
    cout << "Student id: ";
    id = readNumber();
    int i = findStudent(id);
    if (i == -1) {
        cout << "Student not found." << endl;
        return;
    }
    cout << "New name: ";
    getline(cin >> ws, students[i].name);
    cout << "Student updated." << endl;
}

void deleteStudent() {
    int id;
    cout << "Student id: ";
    id = readNumber();
    int i = findStudent(id);
    if (i == -1) {
        cout << "Student not found." << endl;
        return;
    }
    students.erase(students.begin() + i);
    invalidateSchedule();
    cout << "Student deleted." << endl;
}

void registerCourse() {
    int id;
    string code;
    cout << "Student id: ";
    id = readNumber();
    int i = findStudent(id);
    if (i == -1) {
        cout << "Student not found." << endl;
        return;
    }
    cout << "Course code: ";
    cin >> code;
    if (findCourse(code) == -1) {
        cout << "Course not found." << endl;
        return;
    }
    if (students[i].takesCourse(code)) {
        cout << "Student is already registered in this course." << endl;
        return;
    }
    students[i].courses.push_back(code);
    invalidateSchedule();
    cout << "Registered." << endl;
}

void dropCourse() {
    int id;
    string code;
    cout << "Student id: ";
    id = readNumber();
    int i = findStudent(id);
    if (i == -1) {
        cout << "Student not found." << endl;
        return;
    }
    cout << "Course code: ";
    cin >> code;
    bool found = false;
    // Also cleans up duplicates from old data, should they exist.
    for (int k = 0; k < static_cast<int>(students[i].courses.size()); ) {
        if (students[i].courses[k] == code) {
            students[i].courses.erase(students[i].courses.begin() + k);
            found = true;
        } else {
            k++;
        }
    }
    if (found) {
        invalidateSchedule();
        cout << "Course dropped." << endl;
    } else {
        cout << "Student is not registered in this course." << endl;
    }
}

// ---------- courses ----------

void addCourse() {
    Course c;
    cout << "Course code: ";
    cin >> c.code;
    if (findCourse(c.code) != -1) {
        cout << "This course already exists." << endl;
        return;
    }
    cout << "Course name: ";
    getline(cin >> ws, c.name);
    courses.push_back(c);
    cout << "Course added." << endl;
}

void viewCourses() {
    cout << "\n--- Courses ---" << endl;
    for (int i = 0; i < courses.size(); i++) {
        int count = 0;
        for (int k = 0; k < students.size(); k++) {
            if (students[k].takesCourse(courses[i].code)) count++;
        }
        cout << courses[i].code << " - " << courses[i].name << " (" << count << " students)" << endl;
    }
}

void modifyCourse() {
    string code;
    cout << "Course code: ";
    cin >> code;
    int i = findCourse(code);
    if (i == -1) {
        cout << "Course not found." << endl;
        return;
    }

    string newCode;
    cout << "New course code: ";
    cin >> newCode;
    if (newCode != code && findCourse(newCode) != -1) {
        cout << "A course with this code already exists." << endl;
        return;
    }
    cout << "New course name: ";
    getline(cin >> ws, courses[i].name);
    courses[i].code = newCode;

    // update the students and exams that use the old code
    for (int s = 0; s < students.size(); s++) {
        for (int k = 0; k < students[s].courses.size(); k++) {
            if (students[s].courses[k] == code) students[s].courses[k] = newCode;
        }
    }
    for (int e = 0; e < exams.size(); e++) {
        if (exams[e].courseCode == code) exams[e].courseCode = newCode;
    }
    if (newCode != code) invalidateSchedule();
    cout << "Course updated." << endl;
}

void deleteCourse() {
    string code;
    cout << "Course code: ";
    cin >> code;
    int i = findCourse(code);
    if (i == -1) {
        cout << "Course not found." << endl;
        return;
    }
    // Do not leave exams that point at a course which no longer exists.
    for (int e = 0; e < static_cast<int>(exams.size()); e++) {
        if (exams[e].courseCode == code) {
            cout << "Cannot delete this course because it has an exam." << endl;
            cout << "Delete the exam first." << endl;
            return;
        }
    }
    courses.erase(courses.begin() + i);
    for (int s = 0; s < static_cast<int>(students.size()); s++) {
        for (int k = 0; k < static_cast<int>(students[s].courses.size()); ) {
            if (students[s].courses[k] == code)
                students[s].courses.erase(students[s].courses.begin() + k);
            else
                k++;
        }
    }
    invalidateSchedule();
    cout << "Course deleted." << endl;
}

// ---------- exams ----------

// the user picks the official time from the exam period list,
// so it is always in the same format as our timetable
string chooseTime() {
    vector<string> times = scheduler.allTimes();
    cout << "Official time:" << endl;
    for (int i = 0; i < times.size(); i++) {
        cout << "  " << i + 1 << ". " << times[i] << endl;
    }
    int t = 0;
    while (t < 1 || t > times.size()) {
        cout << "Choose 1-" << times.size() << ": ";
        t = readNumber();
    }
    return times[t - 1];
}

void addExam() {
    Exam e;
    e.id = 1;
    for (int i = 0; i < static_cast<int>(exams.size()); i++) {
        if (exams[i].id >= e.id) e.id = exams[i].id + 1;
    }
    cout << "Course code: ";
    cin >> e.courseCode;
    if (findCourse(e.courseCode) == -1) {
        cout << "Course not found." << endl;
        return;
    }
    // Our project allows at most one final exam per course.
    for (int i = 0; i < static_cast<int>(exams.size()); i++) {
        if (exams[i].courseCode == e.courseCode) {
            cout << "An exam already exists for this course." << endl;
            return;
        }
    }
    e.officialSlot = chooseTime();
    exams.push_back(e);
    invalidateSchedule();
    cout << "Exam added with id " << e.id << endl;
}

void viewExams() {
    cout << "\n--- Exams ---" << endl;
    for (int i = 0; i < static_cast<int>(exams.size()); i++) {
        exams[i].print();
        if (exams[i].slot != -1)
            cout << "  Our generated time: " << scheduler.slotName(exams[i].slot) << endl;
    }
}

void modifyExam() {
    int id;
    cout << "Exam id: ";
    id = readNumber();
    int i = findExam(id);
    if (i == -1) {
        cout << "Exam not found." << endl;
        return;
    }
    string code;
    cout << "New course code: ";
    cin >> code;
    if (findCourse(code) == -1) {
        cout << "Course not found." << endl;
        return;
    }
    for (int j = 0; j < static_cast<int>(exams.size()); j++) {
        if (j != i && exams[j].courseCode == code) {
            cout << "An exam already exists for this course." << endl;
            return;
        }
    }
    const bool courseChanged = exams[i].courseCode != code;
    cout << "New official time:" << endl;
    string newOfficial = chooseTime();
    exams[i].courseCode = code;
    exams[i].officialSlot = newOfficial;
    // An official-time-only edit does not change graph conflicts.
    if (courseChanged) invalidateSchedule();
    cout << "Exam updated." << endl;
}

void deleteExam() {
    int id;
    cout << "Exam id: ";
    id = readNumber();
    int i = findExam(id);
    if (i == -1) {
        cout << "Exam not found." << endl;
        return;
    }
    exams.erase(exams.begin() + i);
    invalidateSchedule();
    cout << "Exam deleted." << endl;
}

// ---------- files (shared with GUI via ProjectData.h) ----------

bool saveTimetable() {
    string error;
    if (!ProjectData::saveTimetable(exams, scheduler, error)) {
        cerr << "Save error: " << error << endl;
        return false;
    }
    return true;
}

bool saveAll() {
    string error;
    if (!ProjectData::saveAll(students, courses, exams, scheduler, error)) {
        cerr << "Save error: " << error << endl;
        return false;
    }
    cout << "Data saved." << endl;
    return true;
}

void addSampleStudent(int id, string name, vector<string> list) {
    Student s;
    s.id = id;
    s.name = name;
    s.courses = list;
    students.push_back(s);
}

void addSampleCourse(string code, string name) {
    Course c;
    c.code = code;
    c.name = name;
    courses.push_back(c);
}

void addSampleExam(int id, string code, string official) {
    Exam e;
    e.id = id;
    e.courseCode = code;
    e.officialSlot = official;
    exams.push_back(e);
}

void loadSampleData() {
    students.clear();
    courses.clear();
    exams.clear();

    // our real LAU Fall 2026 courses (labs and some courses have no final exam)
    addSampleCourse("COE324", "Microprocessors - Lab");
    addSampleCourse("COE414", "Operating Systems");
    addSampleCourse("COE415B", "Computer Programming II Lab");
    addSampleCourse("COE418", "Database Systems");
    addSampleCourse("COE423", "Computer Architecture");
    addSampleCourse("COE493", "Professionalism in Engineering");
    addSampleCourse("COE546", "Machine Learning");
    addSampleCourse("COE547", "Deep Learning");
    addSampleCourse("ELE442", "Control Systems");
    addSampleCourse("ELE443", "Control Systems Lab");
    addSampleCourse("ELE537", "Communication Systems");

    // students 1, 2, 3 are the example group (1 and 2 take the same courses)
    addSampleStudent(1, "Sara Nassar", {"COE324", "COE415B", "COE418", "COE423", "COE493", "COE546", "ELE537"});
    addSampleStudent(2, "Eva", {"COE324", "COE415B", "COE418", "COE423", "COE493", "COE546", "ELE537"});
    addSampleStudent(3, "Nour Aoun", {"COE324", "COE414", "COE415B", "COE418", "ELE442", "ELE443", "ELE537", "COE547"});

    // extra students (made up) taking our real courses, to add more conflicts
    addSampleStudent(4, "Karim Saleh", {"COE414", "COE423", "COE493"});
    addSampleStudent(5, "Lina Haddad", {"COE546", "ELE442", "ELE443"});
    addSampleStudent(6, "Maya Fares", {"COE418", "COE547"});
    addSampleStudent(7, "Jad Khoury", {"ELE537", "COE324"});

    // real official final exam times (LAU "My Final Exams", Fall 2026)
    addSampleExam(1, "COE414", "Fri 11-Dec 14:45-16:45");
    addSampleExam(2, "COE418", "Tue 15-Dec 17:00-19:00");
    addSampleExam(3, "COE423", "Thu 17-Dec 12:30-14:30");
    addSampleExam(4, "COE546", "Wed 09-Dec 17:00-19:00");
    addSampleExam(5, "ELE442", "Tue 08-Dec 08:00-10:00");
    addSampleExam(6, "ELE537", "Thu 17-Dec 14:45-16:45");

    cout << "Default data loaded." << endl;
}

// ---------- menus ----------

void studentMenu() {
    int choice = -1;
    while (choice != 0) {
        cout << "\n--- Students ---" << endl;
        cout << "1. Add student" << endl;
        cout << "2. View students" << endl;
        cout << "3. Modify student" << endl;
        cout << "4. Delete student" << endl;
        cout << "5. Register in a course" << endl;
        cout << "6. Drop a course" << endl;
        cout << "0. Back" << endl;
        cout << "Choice: ";
        choice = readNumber();

        switch (choice) {
            case 1: addStudent(); break;
            case 2: viewStudents(); break;
            case 3: modifyStudent(); break;
            case 4: deleteStudent(); break;
            case 5: registerCourse(); break;
            case 6: dropCourse(); break;
            case 0: break;
            default: cout << "Invalid menu choice." << endl; break;
        }
    }
}

void courseMenu() {
    int choice = -1;
    while (choice != 0) {
        cout << "\n--- Courses ---" << endl;
        cout << "1. Add course" << endl;
        cout << "2. View courses" << endl;
        cout << "3. Modify course" << endl;
        cout << "4. Delete course" << endl;
        cout << "0. Back" << endl;
        cout << "Choice: ";
        choice = readNumber();

        switch (choice) {
            case 1: addCourse(); break;
            case 2: viewCourses(); break;
            case 3: modifyCourse(); break;
            case 4: deleteCourse(); break;
            case 0: break;
            default: cout << "Invalid menu choice." << endl; break;
        }
    }
}

void examMenu() {
    int choice = -1;
    while (choice != 0) {
        cout << "\n--- Exams ---" << endl;
        cout << "1. Add exam" << endl;
        cout << "2. View exams" << endl;
        cout << "3. Modify exam" << endl;
        cout << "4. Delete exam" << endl;
        cout << "0. Back" << endl;
        cout << "Choice: ";
        choice = readNumber();

        switch (choice) {
            case 1: addExam(); break;
            case 2: viewExams(); break;
            case 3: modifyExam(); break;
            case 4: deleteExam(); break;
            case 0: break;
            default: cout << "Invalid menu choice." << endl; break;
        }
    }
}

// personal component: every report here uses only the 3 group members
void groupMenu(int id1, int id2, int id3) {
    int choice = -1;
    while (choice != 0) {
        cout << "\n--- Our group (" << id1 << ", " << id2 << ", " << id3 << ") ---" << endl;
        cout << "1. Group timetable" << endl;
        cout << "2. Group conflict report" << endl;
        cout << "3. Compare group timetable with official" << endl;
        cout << "4. Test different orders for the group" << endl;
        cout << "0. Back" << endl;
        cout << "Choice: ";
        choice = readNumber();

        if (choice >= 1 && choice <= 4) {
            scheduler.groupReport(exams, students, id1, id2, id3, choice);
        } else if (choice != 0) {
            cout << "Invalid menu choice." << endl;
        }
    }
}

int main() {
    srand(time(0));

    string loadMessage;
    ProjectData::LoadResult startup =
        ProjectData::loadAll(students, courses, exams, scheduler, loadMessage);
    if (startup == ProjectData::LoadResult::Error) {
        cerr << "Startup error: " << loadMessage << endl;
        cerr << "Correct or back up the JSON files. No files were overwritten." << endl;
        return 1;
    }
    if (startup == ProjectData::LoadResult::MissingAll) {
        loadSampleData();
        if (!saveAll()) return 1;
    }
    if (!loadMessage.empty()) cout << "Warning: " << loadMessage << endl;

    int choice = -1;
    while (choice != 0) {
        cout << "\n===== EXAM SCHEDULING SYSTEM =====" << endl;
        cout << "1. Students" << endl;
        cout << "2. Courses" << endl;
        cout << "3. Exams" << endl;
        cout << "4. Make timetable" << endl;
        cout << "5. Show timetable" << endl;
        cout << "6. Conflict report" << endl;
        cout << "7. Group timetable" << endl;
        cout << "8. Compare with official timetable" << endl;
        cout << "9. Test different orders" << endl;
        cout << "10. Save" << endl;
        cout << "11. Reset to default data" << endl;
        cout << "0. Exit" << endl;
        cout << "Choice: ";
        choice = readNumber();

        if (choice == 1) {
            studentMenu();
        } else if (choice == 2) {
            courseMenu();
        } else if (choice == 3) {
            examMenu();
        } else if (choice == 4) {
            int slots = scheduler.makeTimetable(exams, students);
            cout << "Timetable made. Order picked by the system: " << scheduler.lastOrder << "." << endl;
            cout << "Total time slots needed: " << slots << " (exam period has " << scheduler.maxSlots() << ")" << endl;
            if (scheduler.tooManySlots(slots)) {
                cout << "Warning: the exams do not fit in the exam period." << endl;
            }
            // Save the inputs and the generated timetable together.
            if (saveAll())
                cout << "Timetable and input data saved together." << endl;
        } else if (choice == 5) {
            scheduler.showTimetable(exams);
        } else if (choice == 6) {
            scheduler.conflictReport(exams, students);
        } else if (choice == 7) {
            int id1, id2, id3;
            cout << "Enter the 3 student ids of the group: ";
            id1 = readNumber();
            id2 = readNumber();
            id3 = readNumber();
            groupMenu(id1, id2, id3);
        } else if (choice == 8) {
            if (!ProjectData::hasTimetable(exams)) {
                cout << "Make the timetable first (option 4)." << endl;
            } else {
                scheduler.compareWithOfficial(exams, students);
            }
        } else if (choice == 9) {
            scheduler.testOrders(exams, students);
        } else if (choice == 10) {
            saveAll();
        } else if (choice == 11) {
            string confirmation;
            cout << "Reset and overwrite saved JSON files? Type YES: ";
            cin >> confirmation;
            if (confirmation == "YES") {
                loadSampleData();
                if (!saveAll()) cerr << "Reset was loaded but could not be saved." << endl;
            } else {
                cout << "Reset cancelled." << endl;
            }
        } else if (choice != 0) {
            cout << "Invalid menu choice." << endl;
        }
    }

    cout << "Goodbye!" << endl;
    return 0;
}

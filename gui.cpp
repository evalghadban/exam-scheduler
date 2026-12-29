// GUI version of the Exam Scheduling System (Dear ImGui + Win32 + DirectX 11)
// Build:
//   g++ -std=c++17 -static gui.cpp imgui/*.cpp -Iimgui -o exam_scheduler_gui.exe -ld3d11 -ld3dcompiler -ldwmapi -lgdi32 -mwindows

#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <ctime>
#include <cstring>
#include "ProjectData.h"
#include <d3d11.h>
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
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

string message = "";  // status text shown at the top
string report = "";   // output of the reports tab
bool protectSavedData = false; // true if input JSON failed validation at startup

// ---------- helpers (same as main.cpp) ----------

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

// ---------- files (shared rules with main.cpp) ----------

bool saveTimetable() {
    string error;
    if (!ProjectData::saveTimetable(exams, scheduler, error)) {
        message = "Save error: " + error;
        return false;
    }
    return true;
}

bool saveAll() {
    string error;
    if (!ProjectData::saveAll(students, courses, exams, scheduler, error)) {
        message = "Save error: " + error;
        return false;
    }
    return true;
}

void invalidateSchedule() {
    if (protectSavedData) {
        for (auto& exam : exams) exam.slot = -1;
        message = "Data not loaded: Reset or repair JSON before saving.";
        return;
    }
    string error;
    if (!ProjectData::invalidateTimetable(exams, scheduler, error))
        message = "Could not invalidate saved timetable: " + error;
    else
        message += " Regenerate timetable.";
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
}

// The Scheduler prints with cout. This catches everything it prints
// into the "report" string so we can show it in the window.
ostringstream captured;
streambuf* oldCout;

void startCapture() {
    captured.str("");
    oldCout = cout.rdbuf(captured.rdbuf());
}

void stopCapture() {
    cout.rdbuf(oldCout);
    report = captured.str();
}

// dropdown to pick a course code; returns true when the user picks one
bool courseCombo(const char* label, string& selected) {
    bool changed = false;
    if (ImGui::BeginCombo(label, selected.c_str())) {
        for (int i = 0; i < courses.size(); i++) {
            if (ImGui::Selectable(courses[i].code.c_str(), selected == courses[i].code)) {
                selected = courses[i].code;
                changed = true;
            }
        }
        ImGui::EndCombo();
    }
    return changed;
}

// drop-down list of the exam period times, so the official time
// is always in the same format as our timetable
bool timeCombo(const char* label, string& selected) {
    bool changed = false;
    vector<string> times = scheduler.allTimes();
    if (ImGui::BeginCombo(label, selected.c_str())) {
        for (int i = 0; i < times.size(); i++) {
            if (ImGui::Selectable(times[i].c_str(), selected == times[i])) {
                selected = times[i];
                changed = true;
            }
        }
        ImGui::EndCombo();
    }
    return changed;
}

// ---------- tabs ----------

void studentsTab() {
    static char newName[64] = "";
    static int selectedId = -1;
    static char editName[64] = "";
    static string courseToAdd = "";

    // add a student
    ImGui::SetNextItemWidth(250);
    ImGui::InputText("##newname", newName, sizeof(newName));
    ImGui::SameLine();
    if (ImGui::Button("Add student") && strlen(newName) > 0) {
        Student s;
        s.id = 1;
        for (int i = 0; i < students.size(); i++) {
            if (students[i].id >= s.id) s.id = students[i].id + 1;
        }
        s.name = newName;
        students.push_back(s);
        message = "Student added with id " + to_string(s.id);
        newName[0] = '\0';
    }

    ImGui::Separator();
    ImGui::Text("Click a student to edit it:");

    // list of students
    if (ImGui::BeginTable("students", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg, ImVec2(0, 300))) {
        ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed, 40);
        ImGui::TableSetupColumn("Name");
        ImGui::TableSetupColumn("Courses");
        ImGui::TableHeadersRow();

        for (int i = 0; i < students.size(); i++) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            string idText = to_string(students[i].id);
            if (ImGui::Selectable(idText.c_str(), selectedId == students[i].id, ImGuiSelectableFlags_SpanAllColumns)) {
                selectedId = students[i].id;
                strncpy(editName, students[i].name.c_str(), sizeof(editName) - 1);
                editName[sizeof(editName) - 1] = '\0';
            }
            ImGui::TableNextColumn();
            ImGui::Text("%s", students[i].name.c_str());
            ImGui::TableNextColumn();
            string list = "";
            for (int k = 0; k < students[i].courses.size(); k++) {
                list += students[i].courses[k] + "  ";
            }
            ImGui::Text("%s", list.c_str());
        }
        ImGui::EndTable();
    }

    // edit the selected student
    int i = findStudent(selectedId);
    if (i == -1) return;

    ImGui::Separator();
    ImGui::Text("Selected: %s (id %d)", students[i].name.c_str(), students[i].id);

    ImGui::SetNextItemWidth(250);
    ImGui::InputText("##editname", editName, sizeof(editName));
    ImGui::SameLine();
    if (ImGui::Button("Rename") && strlen(editName) > 0) {
        students[i].name = editName;
        message = "Student updated.";
    }

    ImGui::SetNextItemWidth(250);
    courseCombo("##addcourse", courseToAdd);
    ImGui::SameLine();
    if (ImGui::Button("Register in course") && courseToAdd != "") {
        if (students[i].takesCourse(courseToAdd)) {
            message = "Already registered in " + courseToAdd;
        } else {
            students[i].courses.push_back(courseToAdd);
            message = "Registered in " + courseToAdd;
            invalidateSchedule();
        }
    }

    ImGui::Text("Drop a course:");
    for (int k = 0; k < students[i].courses.size(); k++) {
        ImGui::SameLine();
        string label = "Drop " + students[i].courses[k];
        if (ImGui::Button(label.c_str())) {
            message = "Dropped " + students[i].courses[k];
            students[i].courses.erase(students[i].courses.begin() + k);
            invalidateSchedule();
            break;
        }
    }

    if (ImGui::Button("Delete this student")) {
        students.erase(students.begin() + i);
        selectedId = -1;
        message = "Student deleted.";
        invalidateSchedule();
    }
}

void coursesTab() {
    static char code[32] = "";
    static char name[64] = "";

    ImGui::SetNextItemWidth(120);
    ImGui::InputTextWithHint("##code", "Code", code, sizeof(code));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(250);
    ImGui::InputTextWithHint("##name", "Name", name, sizeof(name));
    ImGui::SameLine();
    if (ImGui::Button("Add course") && strlen(code) > 0 && strlen(name) > 0) {
        if (findCourse(code) != -1) {
            message = "This course already exists.";
        } else {
            Course c;
            c.code = code;
            c.name = name;
            courses.push_back(c);
            message = "Course added.";
            code[0] = '\0';
            name[0] = '\0';
        }
    }

    ImGui::Separator();

    static int selected = -1;       // index of the course being edited
    static char editCode[32] = "";
    static char editName[64] = "";

    int toDelete = -1;
    if (ImGui::BeginTable("courses", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Code");
        ImGui::TableSetupColumn("Name");
        ImGui::TableSetupColumn("Students");
        ImGui::TableSetupColumn("");
        ImGui::TableHeadersRow();

        for (int i = 0; i < courses.size(); i++) {
            int count = 0;
            for (int k = 0; k < students.size(); k++) {
                if (students[k].takesCourse(courses[i].code)) count++;
            }
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::Text("%s", courses[i].code.c_str());
            ImGui::TableNextColumn();
            ImGui::Text("%s", courses[i].name.c_str());
            ImGui::TableNextColumn();
            ImGui::Text("%d", count);
            ImGui::TableNextColumn();
            ImGui::PushID(i);
            if (ImGui::SmallButton("Edit")) {
                selected = i;
                strncpy(editCode, courses[i].code.c_str(), sizeof(editCode) - 1);
                editCode[sizeof(editCode) - 1] = '\0';
                strncpy(editName, courses[i].name.c_str(), sizeof(editName) - 1);
                editName[sizeof(editName) - 1] = '\0';
            }
            ImGui::SameLine();
            if (ImGui::SmallButton("Delete")) toDelete = i;
            ImGui::PopID();
        }
        ImGui::EndTable();
    }

    // edit the selected course
    if (selected >= 0 && selected < courses.size()) {
        ImGui::Separator();
        ImGui::Text("Editing %s", courses[selected].code.c_str());
        ImGui::SetNextItemWidth(120);
        ImGui::InputText("##editcode", editCode, sizeof(editCode));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(250);
        ImGui::InputText("##editname", editName, sizeof(editName));
        ImGui::SameLine();
        if (ImGui::Button("Save changes") && strlen(editCode) > 0 && strlen(editName) > 0) {
            string oldCode = courses[selected].code;
            string newCode = editCode;
            if (newCode != oldCode && findCourse(newCode) != -1) {
                message = "A course with this code already exists.";
            } else {
                courses[selected].code = newCode;
                courses[selected].name = editName;
                // update the students and exams that use the old code
                for (int s = 0; s < students.size(); s++) {
                    for (int k = 0; k < students[s].courses.size(); k++) {
                        if (students[s].courses[k] == oldCode) students[s].courses[k] = newCode;
                    }
                }
                for (int e = 0; e < exams.size(); e++) {
                    if (exams[e].courseCode == oldCode) exams[e].courseCode = newCode;
                }
                message = "Course updated.";
                if (newCode != oldCode) invalidateSchedule();
                selected = -1;
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) selected = -1;
    }

    if (toDelete != -1) {
        selected = -1;
        string c = courses[toDelete].code;
        bool hasExam = false;
        for (int e = 0; e < static_cast<int>(exams.size()); e++) {
            if (exams[e].courseCode == c) {
                hasExam = true;
                break;
            }
        }
        if (hasExam) {
            message = "Cannot delete this course. Delete its exam first.";
        } else {
            courses.erase(courses.begin() + toDelete);
            for (int st = 0; st < static_cast<int>(students.size()); st++) {
                for (int k = 0; k < static_cast<int>(students[st].courses.size()); ) {
                    if (students[st].courses[k] == c)
                        students[st].courses.erase(students[st].courses.begin() + k);
                    else
                        k++;
                }
            }
            message = "Course deleted.";
            invalidateSchedule();
        }
    }
}

void examsTab() {
    static string newCourse = "";
    static string newTime = "";
    static int selectedId = -1;
    static string editCourse = "";
    static string editTime = "";

    // add an exam
    ImGui::SetNextItemWidth(150);
    courseCombo("##newcourse", newCourse);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(240);
    timeCombo("##newtime", newTime);
    ImGui::SameLine();
    if (ImGui::Button("Add exam") && newCourse != "" && newTime != "") {
        bool alreadyExists = false;
        for (const auto& existing : exams)
            if (existing.courseCode == newCourse) alreadyExists = true;
        if (findCourse(newCourse) == -1) {
            message = "Course not found.";
        } else if (alreadyExists) {
            message = "An exam already exists for this course.";
        } else {
            Exam e;
            e.id = 1;
            for (int i = 0; i < static_cast<int>(exams.size()); i++) {
                if (exams[i].id >= e.id) e.id = exams[i].id + 1;
            }
            e.courseCode = newCourse;
            e.officialSlot = newTime;
            exams.push_back(e);
            message = "Exam added with id " + to_string(e.id);
            newTime = "";
            invalidateSchedule();
        }
    }

    ImGui::Separator();
    ImGui::Text("Click an exam to edit it:");

    if (ImGui::BeginTable("exams", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed, 40);
        ImGui::TableSetupColumn("Course");
        ImGui::TableSetupColumn("Official time");
        ImGui::TableSetupColumn("Our slot");
        ImGui::TableHeadersRow();

        for (int i = 0; i < exams.size(); i++) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            string idText = to_string(exams[i].id);
            if (ImGui::Selectable(idText.c_str(), selectedId == exams[i].id, ImGuiSelectableFlags_SpanAllColumns)) {
                selectedId = exams[i].id;
                editCourse = exams[i].courseCode;
                editTime = exams[i].officialSlot;
            }
            ImGui::TableNextColumn();
            ImGui::Text("%s", exams[i].courseCode.c_str());
            ImGui::TableNextColumn();
            ImGui::Text("%s", exams[i].officialSlot.c_str());
            ImGui::TableNextColumn();
            if (exams[i].slot == -1) {
                ImGui::Text("not scheduled");
            } else {
                ImGui::Text("%s", scheduler.slotName(exams[i].slot).c_str());
            }
        }
        ImGui::EndTable();
    }

    int i = findExam(selectedId);
    if (i == -1) return;

    ImGui::Separator();
    ImGui::Text("Selected exam %d", exams[i].id);
    ImGui::SetNextItemWidth(150);
    courseCombo("##editcourse", editCourse);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(240);
    timeCombo("##edittime", editTime);
    ImGui::SameLine();
    if (ImGui::Button("Save changes")) {
        bool duplicate = false;
        for (int j = 0; j < static_cast<int>(exams.size()); j++) {
            if (j != i && exams[j].courseCode == editCourse) duplicate = true;
        }
        if (findCourse(editCourse) == -1) {
            message = "Course not found.";
        } else if (duplicate) {
            message = "An exam already exists for this course.";
        } else if (editTime.empty()) {
            message = "Choose an official exam time.";
        } else {
            bool changedCourse = exams[i].courseCode != editCourse;
            exams[i].courseCode = editCourse;
            exams[i].officialSlot = editTime;
            message = "Exam updated.";
            if (changedCourse) invalidateSchedule();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Delete exam")) {
        exams.erase(exams.begin() + i);
        selectedId = -1;
        message = "Exam deleted.";
        invalidateSchedule();
    }
}

void timetableTab() {
    // the system picks the exam order itself (the one that needs the fewest slots)
    if (ImGui::Button("Make timetable")) {
        if (protectSavedData) {
            message = "Cannot save timetable: repair JSON or confirm Reset first.";
            return;
        }
        int slots = scheduler.makeTimetable(exams, students);
        if (saveAll())
            message = "Timetable made. Order picked by the system: " + scheduler.lastOrder + ", " +
                      to_string(slots) + " slots (data and timetable saved).";
    }

    ImGui::Separator();

    // how many slots are used
    int slots = 0;
    for (int i = 0; i < exams.size(); i++) {
        if (exams[i].slot + 1 > slots) slots = exams[i].slot + 1;
    }
    if (slots == 0) {
        ImGui::Text("No timetable yet. Press \"Make timetable\".");
        return;
    }

    if (ImGui::BeginTable("timetable", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Slot", ImGuiTableColumnFlags_WidthFixed, 50);
        ImGui::TableSetupColumn("Time", ImGuiTableColumnFlags_WidthFixed, 240);
        ImGui::TableSetupColumn("Exams");
        ImGui::TableHeadersRow();

        for (int s = 0; s < slots; s++) {
            string list = "";
            for (int i = 0; i < exams.size(); i++) {
                if (exams[i].slot == s) list += exams[i].courseCode + "   ";
            }
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::Text("%d", s + 1);
            ImGui::TableNextColumn();
            ImGui::Text("%s", scheduler.slotName(s).c_str());
            ImGui::TableNextColumn();
            ImGui::Text("%s", list.c_str());
        }
        ImGui::EndTable();
    }
    ImGui::Text("Total time slots needed: %d (exam period has %d)", slots, scheduler.maxSlots());
    if (scheduler.tooManySlots(slots)) {
        ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "Warning: the exams do not fit in the exam period.");
    }
}

void reportsTab() {
    static int id1 = 1, id2 = 2, id3 = 3;

    if (ImGui::Button("Conflict report")) {
        startCapture();
        scheduler.conflictReport(exams, students);
        stopCapture();
    }
    ImGui::SameLine();
    if (ImGui::Button("Compare with official")) {
        if (!ProjectData::hasTimetable(exams)) {
            report = "Make the timetable first (Timetable tab).";
        } else {
            startCapture();
            scheduler.compareWithOfficial(exams, students);
            stopCapture();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Test different orders")) {
        startCapture();
        scheduler.testOrders(exams, students);
        stopCapture();
    }

    ImGui::Separator();
    ImGui::Text("Our group - student ids:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(80);
    ImGui::InputInt("##id1", &id1, 0);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(80);
    ImGui::InputInt("##id2", &id2, 0);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(80);
    ImGui::InputInt("##id3", &id3, 0);

    // each group report is shown on its own
    const char* groupButtons[4] = {"Group timetable", "Group conflicts",
                                   "Group vs official", "Group orders"};
    for (int b = 0; b < 4; b++) {
        if (b > 0) ImGui::SameLine();
        if (ImGui::Button(groupButtons[b])) {
            startCapture();
            scheduler.groupReport(exams, students, id1, id2, id3, b + 1);
            stopCapture();
        }
    }

    ImGui::Separator();
    ImGui::BeginChild("report", ImVec2(0, 0), ImGuiChildFlags_Borders);
    ImGui::TextUnformatted(report.c_str());
    ImGui::EndChild();
}

void drawGui() {
    // one window that fills the whole app window
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::Begin("Exam Scheduling System", nullptr,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove);

    if (ImGui::Button("Save")) {
        if (protectSavedData) message = "Cannot save: repair JSON or confirm Reset first.";
        else if (saveAll()) message = "Data saved.";
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset to default data")) {
        ImGui::OpenPopup("Confirm reset");
    }
    if (ImGui::BeginPopupModal("Confirm reset", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Replace all current and saved data with the defaults?");
        if (ImGui::Button("Yes, reset")) {
            loadSampleData();
            protectSavedData = false;
            if (saveAll()) message = "Default data loaded and saved.";
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "%s", message.c_str());

    if (ImGui::BeginTabBar("tabs")) {
        if (ImGui::BeginTabItem("Students"))  { studentsTab();  ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Courses"))   { coursesTab();   ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Exams"))     { examsTab();     ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Timetable")) { timetableTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Reports"))   { reportsTab();   ImGui::EndTabItem(); }
        ImGui::EndTabBar();
    }

    ImGui::End();
}

// ======================================================================
// Window + DirectX setup below. This is standard Dear ImGui boilerplate,
// you don't need to change it.
// ======================================================================

ID3D11Device* device = nullptr;
ID3D11DeviceContext* deviceContext = nullptr;
IDXGISwapChain* swapChain = nullptr;
ID3D11RenderTargetView* renderTarget = nullptr;
UINT resizeWidth = 0, resizeHeight = 0;

void createRenderTarget() {
    ID3D11Texture2D* backBuffer;
    swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
    device->CreateRenderTargetView(backBuffer, nullptr, &renderTarget);
    backBuffer->Release();
}

void cleanupRenderTarget() {
    if (renderTarget) { renderTarget->Release(); renderTarget = nullptr; }
}

bool createDevice(HWND hwnd) {
    DXGI_SWAP_CHAIN_DESC sd;
    ZeroMemory(&sd, sizeof(sd));
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL level;
    const D3D_FEATURE_LEVEL levels[2] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};
    HRESULT res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels, 2,
                                                D3D11_SDK_VERSION, &sd, &swapChain, &device, &level, &deviceContext);
    if (res == DXGI_ERROR_UNSUPPORTED) // no GPU driver: use the software renderer
        res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, levels, 2,
                                            D3D11_SDK_VERSION, &sd, &swapChain, &device, &level, &deviceContext);
    if (res != S_OK) return false;
    createRenderTarget();
    return true;
}

void cleanupDevice() {
    cleanupRenderTarget();
    if (swapChain) swapChain->Release();
    if (deviceContext) deviceContext->Release();
    if (device) device->Release();
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) return true;
    if (msg == WM_SIZE) {
        if (wParam != SIZE_MINIMIZED) {
            resizeWidth = LOWORD(lParam);
            resizeHeight = HIWORD(lParam);
        }
        return 0;
    }
    if (msg == WM_SYSCOMMAND && (wParam & 0xfff0) == SC_KEYMENU) return 0; // disable ALT menu
    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

int main() {
    srand(time(0));
    string startupNotice;
    ProjectData::LoadResult startup =
        ProjectData::loadAll(students, courses, exams, scheduler, startupNotice);
    if (startup == ProjectData::LoadResult::MissingAll) {
        loadSampleData();
        if (saveAll()) message = "Default data created.";
    } else if (startup == ProjectData::LoadResult::Error) {
        // Prevent a Save from overwriting damaged data until the user explicitly resets.
        protectSavedData = true;
        message = "ERROR: " + startupNotice + " Use Reset to default data if desired.";
    } else if (!startupNotice.empty()) {
        message = "Warning: " + startupNotice;
    }

    // create the window
    WNDCLASSEXW wc = {sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr),
                      nullptr, nullptr, nullptr, nullptr, L"ExamScheduler", nullptr};
    RegisterClassExW(&wc);
    HWND hwnd = CreateWindowW(wc.lpszClassName, L"Exam Scheduling System", WS_OVERLAPPEDWINDOW,
                              100, 100, 1100, 750, nullptr, nullptr, wc.hInstance, nullptr);

    if (!createDevice(hwnd)) {
        cleanupDevice();
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }
    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    // set up ImGui
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr; // don't create imgui.ini
    ImGui::StyleColorsDark();
    ImGui::GetStyle().FrameRounding = 4;

    // use a nicer, bigger Windows font if it exists
    ifstream fontFile("C:\\Windows\\Fonts\\segoeui.ttf");
    if (fontFile.good()) {
        io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 20.0f);
    }
    fontFile.close();

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(device, deviceContext);

    bool running = true;
    while (running) {
        MSG msg;
        while (PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            if (msg.message == WM_QUIT) running = false;
        }
        if (!running) break;

        // window was resized
        if (resizeWidth != 0 && resizeHeight != 0) {
            cleanupRenderTarget();
            swapChain->ResizeBuffers(0, resizeWidth, resizeHeight, DXGI_FORMAT_UNKNOWN, 0);
            resizeWidth = resizeHeight = 0;
            createRenderTarget();
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        drawGui();

        ImGui::Render();
        const float clear[4] = {0.1f, 0.1f, 0.1f, 1.0f};
        deviceContext->OMSetRenderTargets(1, &renderTarget, nullptr);
        deviceContext->ClearRenderTargetView(renderTarget, clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        swapChain->Present(1, 0); // vsync
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    cleanupDevice();
    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    return 0;
}

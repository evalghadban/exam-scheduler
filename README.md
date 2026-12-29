# University Exam Scheduler

A C++17 application that builds a conflict-free university exam timetable using graph coloring. It has a console interface and a Windows desktop GUI built with Dear ImGui.

![Generated timetable](screenshots/timetable.png)

## The problem

Two exams cannot be held at the same time if any student takes both. The goal is to schedule every exam while using as few time slots as possible.

## How it works

1. Each exam is a vertex in a graph.
2. An edge joins two exams that share at least one student.
3. Greedy coloring gives each exam the first slot not used by its neighbours, so a color is a time slot.
4. The result depends on the order the exams are visited, so the program tries 22 orders (original, most conflicts first, and 20 random) and keeps the one that needs the fewest slots.

Slots are spread across the exam days, so a timetable that needs 10 slots or fewer never gives a student two exams on the same day.

## Example result

With the included data (7 students, 11 courses, 6 exams, 13 conflicting pairs):

```
Slot 1 (Mon 07-Dec 08:00-10:00): COE414  COE546
Slot 2 (Tue 08-Dec 08:00-10:00): COE418
Slot 3 (Wed 09-Dec 08:00-10:00): COE423  ELE442
Slot 4 (Thu 10-Dec 08:00-10:00): ELE537
Total time slots needed: 4 (exam period has 50)
```

Four slots is the minimum possible for this data, because four of the exams all conflict with each other.

## Screenshots

**Conflict report:** which exams share students, and who they are.

![Conflict report](screenshots/conflicts.png)

**Comparison with the official timetable:** 4 slots against 6.

![Comparison with the official timetable](screenshots/comparison.png)

## Features

- Add, edit and delete students, courses and exams
- Generate a timetable and view a conflict report
- Compare the generated timetable with an official one and detect clashes
- Compare how different visiting orders affect the result
- Save to JSON, with validation when the data is loaded
- Clear an outdated timetable automatically when registrations or exams change

## Build and run

Run the program from the project folder so it can find the JSON files.

**Console** (any C++17 compiler):

```
g++ -std=c++17 main.cpp -o exam_scheduler
./exam_scheduler
```

**GUI with Visual Studio** (in the Developer PowerShell terminal):

```
cl /std:c++17 /EHsc /O2 /DNOMINMAX /D_HAS_STD_BYTE=0 /Iimgui gui.cpp imgui\*.cpp /Fe:exam_scheduler_gui.exe /link d3d11.lib user32.lib gdi32.lib
.\exam_scheduler_gui.exe
```

**GUI with MinGW-w64:**

```
.\build_gui.bat
.\exam_scheduler_gui.exe
```

## Project structure

| File | Purpose |
|---|---|
| `Graph.h` | Conflict graph and greedy coloring |
| `Scheduler.h` | Timetable generation and reports |
| `ProjectData.h` | JSON saving, loading and validation |
| `Student.h`, `Course.h`, `Exam.h` | Data classes |
| `main.cpp` | Console interface |
| `gui.cpp` | Desktop interface |

## Limitations and next steps

- Greedy coloring does not guarantee the minimum number of slots on larger data. DSatur would be a good next algorithm to compare.
- Rooms, capacity and invigilators are not modelled.

## About this project

Built as a university course project by Eva along with teammates. The team set the requirements, design constraints and changes, and the code was written with the help of an AI coding assistant (Claude Code). Student names other than Eva's are made up.

## Libraries

- [Dear ImGui](https://github.com/ocornut/imgui)
- [nlohmann/json](https://github.com/nlohmann/json)

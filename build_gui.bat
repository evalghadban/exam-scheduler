@echo off
rem Builds exam_scheduler_gui.exe
rem The ImGui library is compiled only once (into imgui\obj). After that,
rem only gui.cpp is recompiled. Delete the imgui\obj folder to force a full rebuild.

if not exist imgui\obj (
    echo Compiling ImGui once, this takes a minute...
    mkdir imgui\obj
    for %%f in (imgui\*.cpp) do (
        g++ -std=c++17 -O2 -c %%f -Iimgui -o imgui\obj\%%~nf.o || exit /b 1
    )
)

echo Compiling gui.cpp...
g++ -std=c++17 -static gui.cpp imgui\obj\*.o -Iimgui -o exam_scheduler_gui.exe -ld3d11 -ld3dcompiler -ldwmapi -lgdi32 -mwindows || exit /b 1
echo Done. Run exam_scheduler_gui.exe

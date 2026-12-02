@echo off
echo Compiling MediQueue ER - Hospital and Emergency Patient Queue System...
if not exist bin mkdir bin
g++ -std=c++17 -Wall -Wextra -O2 src/EmergencyHeap.cpp src/NormalQueue.cpp src/PatientHashTable.cpp src/TreatmentList.cpp src/UndoStack.cpp src/HospitalSystem.cpp src/main.cpp -o bin/hospital_engine.exe
if %errorlevel% neq 0 exit /b %errorlevel%
g++ -std=c++17 -Wall -Wextra -O2 src/EmergencyHeap.cpp src/NormalQueue.cpp src/PatientHashTable.cpp src/TreatmentList.cpp src/UndoStack.cpp src/HospitalSystem.cpp tests/test_suite.cpp -o bin/test_runner.exe
if %errorlevel% neq 0 exit /b %errorlevel%
echo Build succeeded!
echo   CLI App:  bin\hospital_engine.exe
echo   Tests:    bin\test_runner.exe
echo   Web GUI:  python gui_server.py

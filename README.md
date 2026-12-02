# MediQueue ER — Hospital & Emergency Patient Queue System

**Course:** CSE 2103 — Data Structures Lab Project  
**Language:** Pure C++17 (Core Engine with **zero STL containers**) + Python Standard Library Web GUI Bridge

---

## Project Structure

```text
HospitalQueueSystem/
├── src/
│   ├── Patient.h                # Patient model, Severity (1-5), Status enums
│   ├── EmergencyHeap.h / .cpp   # 1. Min-Heap Priority Queue (ER Triage)
│   ├── NormalQueue.h / .cpp     # 2. Circular Array Queue (OPD FIFO)
│   ├── PatientHashTable.h/.cpp  # 3. Hash Table w/ Separate Chaining (O(1) Lookup)
│   ├── TreatmentList.h / .cpp   # 4. Doubly Linked List (Active Wards & Discharge)
│   ├── UndoStack.h / .cpp       # 5. Array Stack (LIFO Undo & Audit Log)
│   ├── HospitalSystem.h / .cpp  # Unified orchestrator connecting all 5 structures
│   └── main.cpp                 # Interactive CLI + JSON --api mode for GUI
├── tests/
│   └── test_suite.cpp           # 83 automated unit & integration tests (all edge cases)
├── web/
│   └── index.html               # Bonus Interactive Web Dashboard (live visualizer)
├── gui_server.py                # Local HTTP bridge connecting web UI <-> C++ engine
├── build.bat                    # One-click Windows MinGW build script
├── start_gui.bat                # One-click GUI launcher
├── README.md                    # Setup & Viva guide
└── REPORT.md                    # Complete CSE 2103 Final Project Report template
```

---

## How to Build & Run

### 1. Compile (Windows MinGW g++)
```bat
build.bat
```
This builds:
- `bin\hospital_engine.exe`
- `bin\test_runner.exe`

### 2. Run Automated Tests (83 Checks)
```bat
bin\test_runner.exe
```

### 3. Run Interactive Console CLI
```bat
bin\hospital_engine.exe
```

### 4. Run Bonus Interactive Web GUI
Double-click `start_gui.bat` or run:
```bat
python gui_server.py
```
Then open `http://127.0.0.1:8765/` in your browser (opens automatically).

---

## Viva Quick Reference (For 2–3 Group Members)

- **Why no STL?** All 5 structures (`EmergencyHeap`, `NormalQueue`, `PatientHashTable`, `TreatmentList`, `UndoStack`) are built manually using raw dynamic arrays (`new[]`/`delete[]`) and raw node pointers (`HashNode*`, `DLLNode*`).
- **How are ties broken in the ER Min-Heap?** `hasHigherPriority(a, b)` compares `a.severity < b.severity` first; if equal, `a.arrivalSeq < b.arrivalSeq` ensures earlier arrivals are treated first.
- **Why Circular Queue for OPD?** Reuses slots via `(rearIdx + 1) % capacity` in $O(1)$ without shifting elements or suffering false overflow.
- **How does Escalation work?** When an OPD patient's severity worsens to `1..3`, `HospitalSystem::updatePatientSeverity()` removes them from `NormalQueue` and inserts them into `EmergencyHeap`, updating `PatientHashTable` in $O(1)$ average time.

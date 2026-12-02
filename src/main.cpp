#include <iostream>
#include <iomanip>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "HospitalSystem.h"

// ---------------- JSON Serialization Helpers (for --api GUI mode) ----------------

static void printJsonEscaped(const char* s) {
    std::putchar('"');
    if (s) {
        for (int i = 0; s[i] != '\0'; i++) {
            unsigned char c = (unsigned char)s[i];
            if (c == '"' || c == '\\') {
                std::putchar('\\');
                std::putchar(c);
            } else if (c == '\n') {
                std::fputs("\\n", stdout);
            } else if (c == '\r') {
                std::fputs("\\r", stdout);
            } else if (c == '\t') {
                std::fputs("\\t", stdout);
            } else if (c >= 32) {
                std::putchar(c);
            }
        }
    }
    std::putchar('"');
}

static void printPatientJson(const Patient& p) {
    std::printf("{\"id\":%d,\"name\":", p.id);
    printJsonEscaped(p.name);
    std::printf(",\"age\":%d,\"contact\":", p.age);
    printJsonEscaped(p.contact);
    std::printf(",\"condition\":");
    printJsonEscaped(p.condition);
    std::printf(",\"severity\":%d,\"severityLabel\":", p.severity);
    printJsonEscaped(severityLabel(p.severity));
    std::printf(",\"arrivalSeq\":%lld,\"status\":%d,\"statusLabel\":", p.arrivalSeq, p.status);
    printJsonEscaped(statusLabel(p.status));
    std::printf(",\"wardOrNotes\":");
    printJsonEscaped(p.wardOrNotes);
    std::putchar('}');
}

static void printStateJson(const HospitalSystem& sys, bool ok, const char* message, const Patient* highlighted = nullptr, const char* locationStr = nullptr) {
    Patient* buf = new Patient[256];
    int count = 0;

    std::printf("{\"ok\":%s,\"message\":", ok ? "true" : "false");
    printJsonEscaped(message);
    std::printf(",\"suggestedNextId\":%d", sys.suggestNextId());

    if (highlighted) {
        std::printf(",\"searchResult\":");
        printPatientJson(*highlighted);
        std::printf(",\"searchLocation\":");
        printJsonEscaped(locationStr ? locationStr : "");
    } else {
        std::printf(",\"searchResult\":null,\"searchLocation\":\"\"");
    }

    // 1. ER Heap (both level-order raw array and sorted priority order)
    sys.getERHeap().traverseLevelOrder(buf, count);
    std::printf(",\"erHeap\":{\"size\":%d,\"capacity\":%d,\"levelOrder\":[",
                sys.getERHeap().getSize(), sys.getERHeap().getCapacity());
    for (int i = 0; i < count; i++) {
        if (i > 0) std::putchar(',');
        printPatientJson(buf[i]);
    }
    std::printf("],\"sortedOrder\":[");
    sys.getERHeap().traverseSorted(buf, count);
    for (int i = 0; i < count; i++) {
        if (i > 0) std::putchar(',');
        printPatientJson(buf[i]);
    }
    std::printf("]}");

    // 2. OPD Circular Queue
    sys.getOPDQueue().traverse(buf, count);
    std::printf(",\"opdQueue\":{\"size\":%d,\"capacity\":%d,\"frontIdx\":%d,\"rearIdx\":%d,\"items\":[",
                sys.getOPDQueue().getSize(), sys.getOPDQueue().getCapacity(),
                sys.getOPDQueue().getFrontIndex(), sys.getOPDQueue().getRearIndex());
    for (int i = 0; i < count; i++) {
        if (i > 0) std::putchar(',');
        printPatientJson(buf[i]);
    }
    std::printf("]}");

    // 3. Hash Table
    sys.getRegistry().traverse(buf, count);
    BucketSummary* bBuf = new BucketSummary[64];
    int bCount = 0;
    sys.getRegistry().getNonEmptyBuckets(bBuf, bCount);
    std::printf(",\"hashTable\":{\"size\":%d,\"capacity\":%d,\"numBuckets\":%d,\"loadFactor\":%.3f,\"buckets\":[",
                sys.getRegistry().getSize(), sys.getRegistry().getMaxCapacity(),
                sys.getRegistry().getNumBuckets(), sys.getRegistry().getLoadFactor());
    for (int i = 0; i < bCount; i++) {
        if (i > 0) std::putchar(',');
        std::printf("{\"bucket\":%d,\"chainLen\":%d}", bBuf[i].bucketIdx, bBuf[i].chainLength);
    }
    std::printf("],\"records\":[");
    for (int i = 0; i < count; i++) {
        if (i > 0) std::putchar(',');
        printPatientJson(buf[i]);
    }
    std::printf("]}");
    delete[] bBuf;

    // 4. Treatment Doubly Linked List
    sys.getTreatmentLog().traverseForward(buf, count);
    std::printf(",\"treatmentList\":{\"size\":%d,\"capacity\":%d,\"forward\":[",
                sys.getTreatmentLog().getSize(), sys.getTreatmentLog().getCapacity());
    for (int i = 0; i < count; i++) {
        if (i > 0) std::putchar(',');
        printPatientJson(buf[i]);
    }
    std::printf("]}");

    // 5. Undo Stack
    ActionRecord* actBuf = new ActionRecord[128];
    int actCount = 0;
    sys.getUndoStack().traverseTopToBottom(actBuf, actCount);
    std::printf(",\"undoStack\":{\"size\":%d,\"capacity\":%d,\"items\":[",
                sys.getUndoStack().getSize(), sys.getUndoStack().getCapacity());
    for (int i = 0; i < actCount; i++) {
        if (i > 0) std::putchar(',');
        std::printf("{\"actionId\":%d,\"type\":%d,\"summary\":", actBuf[i].actionId, actBuf[i].type);
        printJsonEscaped(actBuf[i].summary);
        std::putchar('}');
    }
    std::printf("]}}\n");
    std::fflush(stdout);

    delete[] actBuf;
    delete[] buf;
}

// Pipe-delimited protocol parser for --api mode
// Format:
//   STATE
//   DEMO
//   RESET
//   REGISTER|id|name|age|contact|condition|severity
//   CALL_NEXT|ward
//   UPDATE_SEV|id|newSeverity|newCondition
//   DISCHARGE|id|notes
//   DELETE|id
//   SEARCH|id
//   UNDO
static int splitPipeFields(char* line, char* fields[], int maxFields) {
    int count = 0;
    fields[count++] = line;
    for (int i = 0; line[i] != '\0'; i++) {
        if (line[i] == '|') {
            line[i] = '\0';
            if (count < maxFields) {
                fields[count++] = &line[i + 1];
            }
        }
    }
    return count;
}

static int runApiMode() {
    HospitalSystem sys;
    sys.loadDemoData();

    char line[1024];
    char msg[256];
    while (std::fgets(line, sizeof(line), stdin) != nullptr) {
        size_t len = std::strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }
        if (len == 0) continue;

        char* fields[10];
        int n = splitPipeFields(line, fields, 10);
        const char* cmd = fields[0];

        if (std::strcmp(cmd, "QUIT") == 0) {
            break;
        } else if (std::strcmp(cmd, "STATE") == 0) {
            printStateJson(sys, true, "State loaded.");
        } else if (std::strcmp(cmd, "DEMO") == 0) {
            sys.loadDemoData();
            printStateJson(sys, true, "Loaded 7 sample hospital patients (1 dispatched to ICU).");
        } else if (std::strcmp(cmd, "RESET") == 0) {
            sys.resetAll();
            printStateJson(sys, true, "All data structures cleared.");
        } else if (std::strcmp(cmd, "REGISTER") == 0 && n >= 7) {
            int id = std::atoi(fields[1]);
            const char* name = fields[2];
            int age = std::atoi(fields[3]);
            const char* contact = fields[4];
            const char* cond = fields[5];
            int sev = std::atoi(fields[6]);
            bool ok = sys.registerPatient(id, name, age, contact, cond, sev, nullptr, msg, sizeof(msg));
            printStateJson(sys, ok, msg);
        } else if (std::strcmp(cmd, "CALL_NEXT") == 0) {
            const char* ward = (n >= 2) ? fields[1] : "";
            bool ok = sys.callNextPatient(ward, nullptr, msg, sizeof(msg));
            printStateJson(sys, ok, msg);
        } else if (std::strcmp(cmd, "UPDATE_SEV") == 0 && n >= 4) {
            int id = std::atoi(fields[1]);
            int sev = std::atoi(fields[2]);
            const char* cond = fields[3];
            bool ok = sys.updatePatientSeverity(id, sev, cond, msg, sizeof(msg));
            printStateJson(sys, ok, msg);
        } else if (std::strcmp(cmd, "DISCHARGE") == 0 && n >= 3) {
            int id = std::atoi(fields[1]);
            const char* notes = fields[2];
            bool ok = sys.dischargePatient(id, notes, msg, sizeof(msg));
            printStateJson(sys, ok, msg);
        } else if (std::strcmp(cmd, "DELETE") == 0 && n >= 2) {
            int id = std::atoi(fields[1]);
            bool ok = sys.cancelOrDeletePatient(id, msg, sizeof(msg));
            printStateJson(sys, ok, msg);
        } else if (std::strcmp(cmd, "SEARCH") == 0 && n >= 2) {
            int id = std::atoi(fields[1]);
            char loc[128];
            const Patient* p = sys.findPatient(id, loc, sizeof(loc));
            if (p) {
                std::snprintf(msg, sizeof(msg), "Found #%d (%s) in O(1) Hash Lookup -> %s", id, p->name, loc);
                printStateJson(sys, true, msg, p, loc);
            } else {
                std::snprintf(msg, sizeof(msg), "NOT FOUND: Patient ID #%d does not exist in Hash Table.", id);
                printStateJson(sys, false, msg);
            }
        } else if (std::strcmp(cmd, "UNDO") == 0) {
            bool ok = sys.undoLastAction(msg, sizeof(msg));
            printStateJson(sys, ok, msg);
        } else {
            printStateJson(sys, false, "Unknown or malformed command.");
        }
    }
    return 0;
}

// ---------------- Interactive Console CLI Mode ----------------

static void readLineInput(const char* prompt, char* out, int maxLen) {
    std::cout << prompt;
    if (std::fgets(out, maxLen, stdin) == nullptr) {
        out[0] = '\0';
        return;
    }
    size_t len = std::strlen(out);
    while (len > 0 && (out[len - 1] == '\n' || out[len - 1] == '\r')) {
        out[--len] = '\0';
    }
}

static int readIntInput(const char* prompt, int defaultVal = -1) {
    char buf[64];
    readLineInput(prompt, buf, sizeof(buf));
    if (buf[0] == '\0') return defaultVal;
    return std::atoi(buf);
}

static void printPatientTable(const Patient* arr, int count, const char* title) {
    std::cout << "\n--- " << title << " (" << count << ") ---\n";
    if (count == 0) {
        std::cout << "  [Empty]\n";
        return;
    }
    std::cout << std::left
              << std::setw(7) << "ID"
              << std::setw(20) << "Name"
              << std::setw(5) << "Age"
              << std::setw(14) << "Severity"
              << std::setw(24) << "Condition"
              << std::setw(20) << "Status" << "\n";
    std::cout << std::string(90, '-') << "\n";
    for (int i = 0; i < count; i++) {
        std::cout << std::left
                  << std::setw(7) << arr[i].id
                  << std::setw(20) << arr[i].name
                  << std::setw(5) << arr[i].age
                  << std::setw(14) << severityLabel(arr[i].severity)
                  << std::setw(24) << arr[i].condition
                  << std::setw(20) << statusLabel(arr[i].status) << "\n";
    }
}

static void runCliMode() {
    HospitalSystem sys;
    sys.loadDemoData();

    Patient* buf = new Patient[256];
    ActionRecord* actBuf = new ActionRecord[128];
    char msg[256];

    while (true) {
        std::cout << "\n============================================================\n";
        std::cout << "  MEDIQUEUE ER - Hospital & Emergency Patient Queue System\n";
        std::cout << "  [ER Heap: " << sys.getERHeap().getSize() << "/" << sys.getERHeap().getCapacity()
                  << " | OPD Queue: " << sys.getOPDQueue().getSize() << "/" << sys.getOPDQueue().getCapacity()
                  << " | Registry: " << sys.getRegistry().getSize()
                  << " | Treatment DLL: " << sys.getTreatmentLog().getSize()
                  << " | Undo Stack: " << sys.getUndoStack().getSize() << "]\n";
        std::cout << "============================================================\n";
        std::cout << "  1. Register New Patient (Insert into Heap/Queue + Hash)\n";
        std::cout << "  2. Call Next Patient for Doctor (ExtractMin / Dequeue -> DLL)\n";
        std::cout << "  3. Search Patient by ID (O(1) Hash Lookup)\n";
        std::cout << "  4. Update Patient Severity / Condition (Re-Heapify / Promote)\n";
        std::cout << "  5. Discharge Patient (Update DLL & Registry)\n";
        std::cout << "  6. Cancel / Remove Patient (Delete across structures)\n";
        std::cout << "  7. Undo Last Action (Pop from Undo Stack)\n";
        std::cout << "  8. View All Data Structures (Traverse & Inspect)\n";
        std::cout << "  9. Load Sample Demo Data\n";
        std::cout << "  0. Exit\n";
        int choice = readIntInput("Choose option: ", -1);

        if (choice == 0) {
            std::cout << "Exiting MediQueue ER. Goodbye!\n";
            break;
        } else if (choice == 1) {
            char name[64], contact[24], cond[96];
            std::cout << "Suggested ID: " << sys.suggestNextId() << "\n";
            int id = readIntInput("Patient ID: ", sys.suggestNextId());
            readLineInput("Full Name: ", name, sizeof(name));
            int age = readIntInput("Age: ", 30);
            readLineInput("Contact: ", contact, sizeof(contact));
            readLineInput("Medical Condition: ", cond, sizeof(cond));
            int sev = readIntInput("Severity (1=Critical, 2=High, 3=Moderate, 4=Low, 5=Routine): ", 4);
            sys.registerPatient(id, name, age, contact, cond, sev, nullptr, msg, sizeof(msg));
            std::cout << ">> " << msg << "\n";
        } else if (choice == 2) {
            char ward[64];
            readLineInput("Assign Ward/Room (leave blank for auto): ", ward, sizeof(ward));
            sys.callNextPatient(ward, nullptr, msg, sizeof(msg));
            std::cout << ">> " << msg << "\n";
        } else if (choice == 3) {
            int id = readIntInput("Enter Patient ID to search: ");
            char loc[128];
            const Patient* p = sys.findPatient(id, loc, sizeof(loc));
            if (!p) {
                std::cout << ">> NOT FOUND: Patient ID #" << id << " not in Hash Table.\n";
            } else {
                std::cout << ">> Found #" << p->id << " | " << p->name << " (Age " << p->age << ")\n"
                          << "   Severity: " << severityLabel(p->severity) << " | Condition: " << p->condition << "\n"
                          << "   Status: " << statusLabel(p->status) << " | Location: " << loc << "\n";
            }
        } else if (choice == 4) {
            int id = readIntInput("Enter Patient ID to update: ");
            int sev = readIntInput("New Severity (1..5): ");
            char cond[96];
            readLineInput("New Condition (leave blank to keep existing): ", cond, sizeof(cond));
            sys.updatePatientSeverity(id, sev, cond, msg, sizeof(msg));
            std::cout << ">> " << msg << "\n";
        } else if (choice == 5) {
            int id = readIntInput("Enter Patient ID to discharge: ");
            char notes[64];
            readLineInput("Discharge Notes: ", notes, sizeof(notes));
            sys.dischargePatient(id, notes, msg, sizeof(msg));
            std::cout << ">> " << msg << "\n";
        } else if (choice == 6) {
            int id = readIntInput("Enter Patient ID to remove/cancel: ");
            sys.cancelOrDeletePatient(id, msg, sizeof(msg));
            std::cout << ">> " << msg << "\n";
        } else if (choice == 7) {
            sys.undoLastAction(msg, sizeof(msg));
            std::cout << ">> " << msg << "\n";
        } else if (choice == 8) {
            int cnt = 0;
            sys.getERHeap().traverseSorted(buf, cnt);
            printPatientTable(buf, cnt, "1. Emergency Min-Heap (Priority Order)");

            sys.getOPDQueue().traverse(buf, cnt);
            printPatientTable(buf, cnt, "2. OPD Circular Queue (FIFO Order)");

            sys.getTreatmentLog().traverseForward(buf, cnt);
            printPatientTable(buf, cnt, "3. Treatment & Discharge Doubly Linked List (Forward)");

            sys.getRegistry().traverse(buf, cnt);
            std::cout << "\n--- 4. Master Hash Table (Buckets: " << sys.getRegistry().getNumBuckets()
                      << ", Load Factor: " << std::fixed << std::setprecision(2)
                      << sys.getRegistry().getLoadFactor() << ") ---\n";
            std::cout << "  Total Indexed Records: " << cnt << "\n";

            sys.getUndoStack().traverseTopToBottom(actBuf, cnt);
            std::cout << "\n--- 5. Undo Stack (Top to Bottom: " << cnt << ") ---\n";
            for (int i = 0; i < cnt; i++) {
                std::cout << "  [#" << actBuf[i].actionId << "] " << actBuf[i].summary << "\n";
            }
        } else if (choice == 9) {
            sys.loadDemoData();
            std::cout << ">> Sample demo data reloaded.\n";
        } else {
            std::cout << ">> Invalid choice.\n";
        }
    }

    delete[] actBuf;
    delete[] buf;
}

int main(int argc, char* argv[]) {
    if (argc > 1 && std::strcmp(argv[1], "--api") == 0) {
        return runApiMode();
    }
    runCliMode();
    return 0;
}

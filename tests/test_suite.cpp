#include <cassert>
#include <cstdio>
#include <cstring>
#include "../src/HospitalSystem.h"

static int testsPassed = 0;

static void check(bool cond, const char* name) {
    if (!cond) {
        std::printf("[FAIL] %s\n", name);
        assert(false);
    }
    testsPassed++;
    std::printf("[PASS] %s\n", name);
}

static Patient makePatient(int id, const char* name, int sev, long long seq) {
    Patient p;
    p.id = id;
    safeCopy(p.name, name, sizeof(p.name));
    p.age = 30;
    safeCopy(p.contact, "01700-000000", sizeof(p.contact));
    safeCopy(p.condition, "Test Case", sizeof(p.condition));
    p.severity = sev;
    p.arrivalSeq = seq;
    p.status = (sev <= 3) ? STATUS_WAITING_ER : STATUS_WAITING_OPD;
    return p;
}

static void testEmergencyHeap() {
    std::printf("\n=== Testing EmergencyHeap (Min-Heap Priority Queue) ===\n");
    EmergencyHeap heap(3);
    char err[128];
    Patient out;

    // Empty / Underflow
    check(heap.isEmpty(), "Heap starts empty");
    check(!heap.extractMin(out, err, sizeof(err)), "Heap extractMin handles underflow/empty");
    check(std::strstr(err, "UNDERFLOW") != nullptr, "Heap underflow message verified");
    check(!heap.deleteById(999, nullptr, err, sizeof(err)), "Heap deleteById handles empty");

    // Insert + priority + FIFO tie-breaker
    check(heap.insert(makePatient(1, "Moderate", 3, 1), err, sizeof(err)), "Heap insert sev 3");
    check(heap.insert(makePatient(2, "Critical-B", 1, 3), err, sizeof(err)), "Heap insert sev 1 (seq 3)");
    check(heap.insert(makePatient(3, "Critical-A", 1, 2), err, sizeof(err)), "Heap insert sev 1 (seq 2)");
    check(heap.isFull(), "Heap detects full at capacity 3");

    // Overflow
    check(!heap.insert(makePatient(4, "Overflow", 1, 4), err, sizeof(err)), "Heap insert blocks overflow when full");
    check(std::strstr(err, "OVERFLOW") != nullptr, "Heap overflow message verified");

    // Search + Update
    check(heap.search(2) != -1, "Heap search finds existing patient #2");
    check(heap.search(999) == -1, "Heap search returns -1 for not found");
    check(heap.update(1, 1, "Worsened to Critical", err, sizeof(err)), "Heap update severity 3 -> 1");
    check(!heap.update(999, 2, "None", err, sizeof(err)), "Heap update returns false for not found");

    // Traverse
    Patient buf[10];
    int cnt = 0;
    heap.traverseSorted(buf, cnt);
    check(cnt == 3, "Heap traverseSorted returns all 3 elements");
    check(buf[0].id == 1 && buf[1].id == 3 && buf[2].id == 2,
          "Heap tie-breaker orders seq 1 -> seq 2 -> seq 3 among severity 1");

    // Delete by ID & ExtractMin
    check(heap.deleteById(3, &out, err, sizeof(err)), "Heap deleteById removes middle node #3");
    check(heap.extractMin(out, err, sizeof(err)) && out.id == 1, "Heap extractMin yields #1 first");
    check(heap.extractMin(out, err, sizeof(err)) && out.id == 2, "Heap extractMin yields #2 next");
    check(heap.isEmpty(), "Heap is empty again after extractions");
}

static void testNormalQueue() {
    std::printf("\n=== Testing NormalQueue (Circular Array Queue) ===\n");
    NormalQueue q(3);
    char err[128];
    Patient out;

    check(q.isEmpty(), "Circular queue starts empty");
    check(!q.dequeue(out, err, sizeof(err)), "Circular queue dequeue handles underflow");

    check(q.enqueue(makePatient(10, "P10", 4, 1), err, sizeof(err)), "Queue enqueue #10");
    check(q.enqueue(makePatient(20, "P20", 5, 2), err, sizeof(err)), "Queue enqueue #20");
    check(q.enqueue(makePatient(30, "P30", 4, 3), err, sizeof(err)), "Queue enqueue #30");
    check(q.isFull(), "Circular queue is full at capacity 3");
    check(!q.enqueue(makePatient(40, "P40", 5, 4), err, sizeof(err)), "Circular queue rejects overflow");

    // Wrap-around test
    check(q.dequeue(out, err, sizeof(err)) && out.id == 10, "Queue dequeue yields #10 (FIFO)");
    check(q.enqueue(makePatient(40, "P40", 5, 4), err, sizeof(err)), "Queue enqueue #40 wraps around cleanly");
    check(q.getRearIndex() == 0 && q.getFrontIndex() == 1, "Circular wrap-around indices verified");

    // Search, Update, DeleteById
    check(q.search(30) != -1, "Queue search finds #30");
    check(q.search(999) == -1, "Queue search returns -1 for missing");
    check(q.update(30, 4, "Updated OPD", err, sizeof(err)), "Queue update #30 succeeds");
    check(q.deleteById(30, &out, err, sizeof(err)) && out.id == 30, "Queue deleteById removes #30 from middle");
    check(!q.deleteById(999, nullptr, err, sizeof(err)), "Queue deleteById handles not found");

    Patient buf[10];
    int cnt = 0;
    q.traverse(buf, cnt);
    check(cnt == 2 && buf[0].id == 20 && buf[1].id == 40, "Queue traverse shows #20 then #40");
}

static void testHashTable() {
    std::printf("\n=== Testing PatientHashTable (Separate Chaining) ===\n");
    // Small bucket count (5) to force hash collisions and verify chaining
    PatientHashTable ht(5, 4);
    char err[128];
    Patient out;

    check(ht.isEmpty(), "Hash table starts empty");
    check(!ht.remove(1, nullptr, err, sizeof(err)), "Hash table remove handles empty/underflow");

    // IDs 1, 6, 11 all hash to bucket 1!
    check(ht.insert(makePatient(1, "Alice", 2, 1), err, sizeof(err)), "Hash insert #1 (bucket 1)");
    check(ht.insert(makePatient(6, "Bob", 3, 2), err, sizeof(err)), "Hash insert #6 (collision bucket 1)");
    check(ht.insert(makePatient(11, "Charlie", 4, 3), err, sizeof(err)), "Hash insert #11 (collision bucket 1)");
    check(ht.insert(makePatient(2, "Diana", 5, 4), err, sizeof(err)), "Hash insert #2 (bucket 2)");
    check(ht.isFull(), "Hash table full at maxCapacity 4");
    check(!ht.insert(makePatient(3, "Overflow", 1, 5), err, sizeof(err)), "Hash table blocks overflow");

    check(ht.search(6) != nullptr && std::strcmp(ht.search(6)->name, "Bob") == 0, "Hash search resolves chain #6");
    check(ht.search(99) == nullptr, "Hash search returns nullptr for missing ID");

    Patient updated = makePatient(6, "Bob Updated", 1, 2);
    check(ht.update(6, updated, err, sizeof(err)), "Hash update #6 succeeds");
    check(std::strcmp(ht.search(6)->name, "Bob Updated") == 0, "Hash update persisted");

    check(ht.remove(6, &out, err, sizeof(err)) && out.id == 6, "Hash remove unlinks middle chain node #6");
    check(ht.search(1) != nullptr && ht.search(11) != nullptr, "Remaining chain nodes #1 and #11 intact");

    Patient buf[10];
    int cnt = 0;
    ht.traverse(buf, cnt);
    check(cnt == 3, "Hash traverse visits all 3 remaining records");
}

static void testTreatmentListAndUndoStack() {
    std::printf("\n=== Testing TreatmentList (DLL) & UndoStack ===\n");
    TreatmentList dll(3);
    char err[128];
    Patient out;

    check(dll.isEmpty(), "DLL starts empty");
    check(!dll.deleteById(1, nullptr, err, sizeof(err)), "DLL delete handles empty/underflow");

    check(dll.insertTail(makePatient(101, "T1", 1, 1), err, sizeof(err)), "DLL insertTail #101");
    check(dll.insertTail(makePatient(102, "T2", 2, 2), err, sizeof(err)), "DLL insertTail #102");
    check(dll.insertTail(makePatient(103, "T3", 3, 3), err, sizeof(err)), "DLL insertTail #103");
    check(!dll.insertTail(makePatient(104, "T4", 4, 4), err, sizeof(err)), "DLL blocks overflow at max 3");

    check(dll.update(102, STATUS_DISCHARGED, "Stable", err, sizeof(err)), "DLL update #102 status");
    check(dll.deleteById(102, &out, err, sizeof(err)) && out.id == 102, "DLL delete middle #102");

    Patient fwd[10], bwd[10];
    int cntF = 0, cntB = 0;
    dll.traverseForward(fwd, cntF);
    dll.traverseBackward(bwd, cntB);
    check(cntF == 2 && fwd[0].id == 101 && fwd[1].id == 103, "DLL forward traversal verified");
    check(cntB == 2 && bwd[0].id == 103 && bwd[1].id == 101, "DLL backward traversal verified");

    // UndoStack
    UndoStack st(2);
    ActionRecord r1, r2, r3, popped;
    r1.actionId = 1; safeCopy(r1.summary, "Act 1", sizeof(r1.summary));
    r2.actionId = 2; safeCopy(r2.summary, "Act 2", sizeof(r2.summary));
    r3.actionId = 3; safeCopy(r3.summary, "Act 3", sizeof(r3.summary));

    check(!st.pop(popped, err, sizeof(err)), "Stack pop handles underflow");
    check(st.push(r1, err, sizeof(err)), "Stack push #1");
    check(st.push(r2, err, sizeof(err)), "Stack push #2");
    check(!st.push(r3, err, sizeof(err)), "Stack push handles overflow");
    check(st.searchByActionId(1) == 0, "Stack search finds actionId 1");
    check(st.updateSummary(1, "Act 1 Edited", err, sizeof(err)), "Stack update summary");
    check(st.pop(popped, err, sizeof(err)) && popped.actionId == 2, "Stack pop returns LIFO #2");
    check(st.deleteByActionId(1, &popped, err, sizeof(err)), "Stack deleteByActionId removes #1");
    check(st.isEmpty(), "Stack empty after deletions");
}

static void testIntegratedHospitalWorkflow() {
    std::printf("\n=== Testing Integrated HospitalSystem Workflow ===\n");
    HospitalSystem sys;
    char msg[256];
    Patient p;

    check(!sys.callNextPatient("ER 1", &p, msg, sizeof(msg)), "Dispatch fails gracefully when queues empty");
    check(sys.registerPatient(201, "Hasan", 45, "017", "Mild Cough", SEV_LOW, &p, msg, sizeof(msg)),
          "Register OPD patient #201");
    check(sys.registerPatient(202, "Karim", 60, "018", "Heart Attack", SEV_CRITICAL, &p, msg, sizeof(msg)),
          "Register ER Critical patient #202");

    // Promote #201 from OPD Circular Queue -> ER Min-Heap
    check(sys.updatePatientSeverity(201, SEV_HIGH, "Sudden Chest Tightness", msg, sizeof(msg)),
          "Promote #201 from OPD Queue to ER Heap");
    check(sys.getOPDQueue().getSize() == 0 && sys.getERHeap().getSize() == 2,
          "Queue sizes updated after promotion");

    // Next dispatch must pick #202 (Severity 1) before #201 (Severity 2)
    check(sys.callNextPatient("ICU-1", &p, msg, sizeof(msg)) && p.id == 202,
          "Dispatch selects highest priority #202 (Severity 1)");

    // Undo dispatch -> #202 returns to ER Heap
    check(sys.undoLastAction(msg, sizeof(msg)), "Undo dispatch returns #202 to ER Heap");
    check(sys.getERHeap().getSize() == 2 && sys.getTreatmentLog().getSize() == 0,
          "State accurately restored after Undo");

    // Dispatch, then discharge, then search
    check(sys.callNextPatient("ICU-1", &p, msg, sizeof(msg)) && p.id == 202, "Re-dispatch #202");
    check(sys.dischargePatient(202, "Stabilized", msg, sizeof(msg)), "Discharge #202");
    check(sys.findPatient(202)->status == STATUS_DISCHARGED, "Hash registry reflects Discharged status");
    check(sys.cancelOrDeletePatient(201, msg, sizeof(msg)), "Remove #201 from system");
    check(sys.findPatient(201) == nullptr, "Removed patient #201 no longer in Hash Table");
}

int main() {
    testEmergencyHeap();
    testNormalQueue();
    testHashTable();
    testTreatmentListAndUndoStack();
    testIntegratedHospitalWorkflow();

    std::printf("\nALL %d UNIT & INTEGRATION TESTS PASSED SUCCESSFULLY!\n", testsPassed);
    return 0;
}

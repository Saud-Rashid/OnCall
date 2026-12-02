#ifndef HOSPITAL_SYSTEM_H
#define HOSPITAL_SYSTEM_H

#include "EmergencyHeap.h"
#include "NormalQueue.h"
#include "PatientHashTable.h"
#include "TreatmentList.h"
#include "UndoStack.h"

/**
 * Integrated Hospital & Emergency Patient Queue Controller.
 * Coordinates all 5 custom data structures:
 *   1. EmergencyHeap   (Min-Heap Priority Queue for Severity 1-3)
 *   2. NormalQueue     (Circular Array Queue for Severity 4-5)
 *   3. PatientHashTable (Hash Table with Separate Chaining for O(1) lookup)
 *   4. TreatmentList   (Doubly Linked List for In-Treatment & Discharged log)
 *   5. UndoStack       (LIFO Stack for reversing recent operations)
 */
class HospitalSystem {
private:
    EmergencyHeap erHeap;
    NormalQueue opdQueue;
    PatientHashTable registry;
    TreatmentList treatmentLog;
    UndoStack undoStack;

    long long arrivalCounter;
    int nextActionId;
    int nextAutoId;

    void pushUndo(int type, const Patient& beforeP, const Patient& afterP, const char* summary);

public:
    HospitalSystem(int erCap = 50, int opdCap = 50, int hashBuckets = 53, int maxPatients = 200, int stackCap = 64);

    // Core high-level hospital workflows
    bool registerPatient(int id, const char* name, int age, const char* contact,
                         const char* condition, int severity, Patient* outPatient,
                         char* msg, int msgLen);

    bool callNextPatient(const char* wardName, Patient* outPatient, char* msg, int msgLen);

    bool updatePatientSeverity(int id, int newSeverity, const char* newCondition,
                               char* msg, int msgLen);

    bool dischargePatient(int id, const char* dischargeNotes, char* msg, int msgLen);

    bool cancelOrDeletePatient(int id, char* msg, int msgLen);

    bool undoLastAction(char* msg, int msgLen);

    // O(1) Hash Table search + structure location inspection
    const Patient* findPatient(int id, char* locationOut = nullptr, int locLen = 0) const;

    // Seed sample realistic patients for demo
    void loadDemoData();
    void resetAll();

    // Accessors for UI, CLI display, and JSON serialization
    const EmergencyHeap& getERHeap() const { return erHeap; }
    const NormalQueue& getOPDQueue() const { return opdQueue; }
    const PatientHashTable& getRegistry() const { return registry; }
    const TreatmentList& getTreatmentLog() const { return treatmentLog; }
    const UndoStack& getUndoStack() const { return undoStack; }
    int suggestNextId() const { return nextAutoId; }
};

#endif // HOSPITAL_SYSTEM_H

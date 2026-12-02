#ifndef TREATMENT_LIST_H
#define TREATMENT_LIST_H

#include "Patient.h"

struct DLLNode {
    Patient data;
    DLLNode* prev;
    DLLNode* next;
    DLLNode(const Patient& p) : data(p), prev(nullptr), next(nullptr) {}
};

/**
 * Doubly Linked List for Active Treatment Wards & Discharged Patient History.
 * Supports O(1) tail insertion, O(1) pointer unlinking on delete, and O(n)
 * bidirectional traversal (forward chronological & backward recent-first).
 *
 * Implemented from scratch using raw DLLNode pointers (no STL).
 */
class TreatmentList {
private:
    DLLNode* head;
    DLLNode* tail;
    int count;
    int maxCapacity;

public:
    explicit TreatmentList(int maxRecords = 200);
    ~TreatmentList();

    TreatmentList(const TreatmentList&) = delete;
    TreatmentList& operator=(const TreatmentList&) = delete;

    bool isEmpty() const { return count == 0; }
    bool isFull() const { return count >= maxCapacity; }
    int getSize() const { return count; }
    int getCapacity() const { return maxCapacity; }

    // Core DS Operations (Requirement #4)
    // 1. Insert at tail: O(1)
    bool insertTail(const Patient& p, char* errMsg = nullptr, int errLen = 0);

    // 2. Delete by ID: O(n) search + O(1) relink
    bool deleteById(int id, Patient* removedOut = nullptr, char* errMsg = nullptr, int errLen = 0);

    // 3. Search by ID: O(n)
    DLLNode* searchNode(int id);
    const DLLNode* searchNode(int id) const;
    bool search(int id, Patient* out = nullptr) const;

    // 4. Update treatment status/ward/notes by ID: O(n)
    bool update(int id, int newStatus, const char* wardOrNotes, char* errMsg = nullptr, int errLen = 0);

    // 5. Traverse (Forward & Backward): O(n)
    void traverseForward(Patient* outArray, int& outCount) const;
    void traverseBackward(Patient* outArray, int& outCount) const;
    void clear();
};

#endif // TREATMENT_LIST_H

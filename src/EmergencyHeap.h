#ifndef EMERGENCY_HEAP_H
#define EMERGENCY_HEAP_H

#include "Patient.h"

/**
 * Min-Heap Priority Queue for Emergency Triage.
 * Priority order: lower severity number (1=Critical < 2=High < 3=Moderate) first;
 * ties broken by smaller arrivalSeq (earlier arrival first).
 *
 * Implemented from scratch using a dynamically allocated raw array (no STL containers).
 */
class EmergencyHeap {
private:
    Patient* heap;
    int capacity;
    int size;

    // Helper: returns true if patient a has strictly higher priority than patient b
    bool hasHigherPriority(const Patient& a, const Patient& b) const;
    void swapNodes(int i, int j);

    // O(log n) heap restoration helpers
    void heapifyUp(int idx);
    void heapifyDown(int idx);

public:
    explicit EmergencyHeap(int maxCapacity = 50);
    ~EmergencyHeap();

    // Disable copy to prevent double-free
    EmergencyHeap(const EmergencyHeap&) = delete;
    EmergencyHeap& operator=(const EmergencyHeap&) = delete;

    // Status helpers
    bool isEmpty() const { return size == 0; }
    bool isFull() const { return size >= capacity; }
    int getSize() const { return size; }
    int getCapacity() const { return capacity; }

    // Core DS Operations (Requirement #4)
    // 1. Insert: O(log n) — returns false on overflow (full) or duplicate ID
    bool insert(const Patient& p, char* errMsg = nullptr, int errLen = 0);

    // 2. Delete (Extract Min & Delete by ID)
    // extractMin: O(log n) — returns false on underflow (empty)
    bool extractMin(Patient& out, char* errMsg = nullptr, int errLen = 0);
    // deleteById: O(n) search + O(log n) re-heapify — returns false on empty or not found
    bool deleteById(int id, Patient* removedOut = nullptr, char* errMsg = nullptr, int errLen = 0);

    // Peek highest priority: O(1)
    bool peekMin(Patient& out, char* errMsg = nullptr, int errLen = 0) const;

    // 3. Search by ID: O(n) — returns index in heap array, or -1 if not found
    int search(int id, Patient* out = nullptr) const;

    // 4. Update severity/condition by ID: O(n) search + O(log n) heapify-up/down
    bool update(int id, int newSeverity, const char* newCondition, char* errMsg = nullptr, int errLen = 0);

    // 5. Traverse: O(n) for raw level-order array; O(n log n) for sorted priority snapshot
    void traverseLevelOrder(Patient* outArray, int& outCount) const;
    void traverseSorted(Patient* outArray, int& outCount) const;
    void clear();
};

#endif // EMERGENCY_HEAP_H

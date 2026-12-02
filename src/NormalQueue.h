#ifndef NORMAL_QUEUE_H
#define NORMAL_QUEUE_H

#include "Patient.h"

/**
 * Circular Array Queue for Normal / OPD Patients (FIFO).
 * Reuses freed slots modulo capacity to achieve O(1) enqueue and O(1) dequeue
 * without shifting elements.
 *
 * Implemented from scratch using a raw dynamically allocated array (no STL).
 */
class NormalQueue {
private:
    Patient* data;
    int capacity;
    int frontIdx;
    int rearIdx;
    int count;

public:
    explicit NormalQueue(int maxCapacity = 50);
    ~NormalQueue();

    NormalQueue(const NormalQueue&) = delete;
    NormalQueue& operator=(const NormalQueue&) = delete;

    bool isEmpty() const { return count == 0; }
    bool isFull() const { return count >= capacity; }
    int getSize() const { return count; }
    int getCapacity() const { return capacity; }
    int getFrontIndex() const { return frontIdx; }
    int getRearIndex() const { return rearIdx; }

    // Core DS Operations (Requirement #4)
    // 1. Insert (Enqueue): O(1)
    bool enqueue(const Patient& p, char* errMsg = nullptr, int errLen = 0);

    // 2. Delete (Dequeue front: O(1), Delete by ID: O(n))
    bool dequeue(Patient& out, char* errMsg = nullptr, int errLen = 0);
    bool deleteById(int id, Patient* removedOut = nullptr, char* errMsg = nullptr, int errLen = 0);

    // Peek front: O(1)
    bool peekFront(Patient& out, char* errMsg = nullptr, int errLen = 0) const;

    // 3. Search by ID: O(n) — returns logical offset (0..count-1) or -1 if not found
    int search(int id, Patient* out = nullptr) const;

    // 4. Update patient fields by ID: O(n)
    bool update(int id, int newSeverity, const char* newCondition, char* errMsg = nullptr, int errLen = 0);

    // 5. Traverse front-to-rear: O(n)
    void traverse(Patient* outArray, int& outCount) const;
    void clear();
};

#endif // NORMAL_QUEUE_H

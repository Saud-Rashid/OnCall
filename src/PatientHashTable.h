#ifndef PATIENT_HASH_TABLE_H
#define PATIENT_HASH_TABLE_H

#include "Patient.h"

struct HashNode {
    Patient data;
    HashNode* next;
    HashNode(const Patient& p) : data(p), next(nullptr) {}
};

struct BucketSummary {
    int bucketIdx;
    int chainLength;
};

/**
 * Hash Table with Separate Chaining for Master Patient Registry.
 * Provides O(1) average-case insert, search, update, and delete by Patient ID.
 *
 * Implemented from scratch using raw pointer buckets and singly-linked HashNodes (no STL).
 */
class PatientHashTable {
private:
    HashNode** buckets;
    int numBuckets;
    int count;
    int maxCapacity;

    int hashFunction(int id) const;

public:
    explicit PatientHashTable(int bucketCount = 53, int maxRecords = 200);
    ~PatientHashTable();

    PatientHashTable(const PatientHashTable&) = delete;
    PatientHashTable& operator=(const PatientHashTable&) = delete;

    bool isEmpty() const { return count == 0; }
    bool isFull() const { return count >= maxCapacity; }
    int getSize() const { return count; }
    int getNumBuckets() const { return numBuckets; }
    int getMaxCapacity() const { return maxCapacity; }
    double getLoadFactor() const { return (double)count / (double)numBuckets; }

    // Core DS Operations (Requirement #4)
    // 1. Insert: O(1) average, O(n) worst-case
    bool insert(const Patient& p, char* errMsg = nullptr, int errLen = 0);

    // 2. Delete by ID: O(1) average, O(n) worst-case
    bool remove(int id, Patient* removedOut = nullptr, char* errMsg = nullptr, int errLen = 0);

    // 3. Search by ID: O(1) average, O(n) worst-case
    Patient* search(int id);
    const Patient* search(int id) const;
    int getBucketIndex(int id) const { return hashFunction(id); }

    // 4. Update patient record in-place: O(1) average
    bool update(int id, const Patient& updated, char* errMsg = nullptr, int errLen = 0);
    bool updateStatus(int id, int newStatus, const char* wardOrNotes = nullptr, char* errMsg = nullptr, int errLen = 0);

    // 5. Traverse all records across buckets: O(B + n)
    void traverse(Patient* outArray, int& outCount) const;
    void getNonEmptyBuckets(BucketSummary* outBuckets, int& outBucketCount) const;
    void clear();
};

#endif // PATIENT_HASH_TABLE_H

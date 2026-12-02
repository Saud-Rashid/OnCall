#include "PatientHashTable.h"

PatientHashTable::PatientHashTable(int bucketCount, int maxRecords) {
    numBuckets = (bucketCount > 0) ? bucketCount : 53;
    maxCapacity = (maxRecords > 0) ? maxRecords : 200;
    buckets = new HashNode*[numBuckets];
    for (int i = 0; i < numBuckets; i++) {
        buckets[i] = nullptr;
    }
    count = 0;
}

PatientHashTable::~PatientHashTable() {
    clear();
    delete[] buckets;
    buckets = nullptr;
}

int PatientHashTable::hashFunction(int id) const {
    int h = id % numBuckets;
    return (h < 0) ? (h + numBuckets) : h;
}

bool PatientHashTable::insert(const Patient& p, char* errMsg, int errLen) {
    if (isFull()) {
        safeCopy(errMsg, "OVERFLOW: Master Patient Hash Table reached maximum capacity.", errLen);
        return false;
    }
    if (p.id <= 0) {
        safeCopy(errMsg, "INVALID: Patient ID must be a positive integer.", errLen);
        return false;
    }
    int idx = hashFunction(p.id);
    HashNode* cur = buckets[idx];
    while (cur != nullptr) {
        if (cur->data.id == p.id) {
            safeCopy(errMsg, "DUPLICATE: Patient ID already registered in Hash Table.", errLen);
            return false;
        }
        cur = cur->next;
    }

    // Insert at head of bucket chain: O(1)
    HashNode* node = new HashNode(p);
    node->next = buckets[idx];
    buckets[idx] = node;
    count++;
    safeCopy(errMsg, "OK", errLen);
    return true;
}

bool PatientHashTable::remove(int id, Patient* removedOut, char* errMsg, int errLen) {
    if (isEmpty()) {
        safeCopy(errMsg, "UNDERFLOW: Patient Hash Table is empty.", errLen);
        return false;
    }
    int idx = hashFunction(id);
    HashNode* cur = buckets[idx];
    HashNode* prev = nullptr;

    while (cur != nullptr) {
        if (cur->data.id == id) {
            if (removedOut) {
                *removedOut = cur->data;
            }
            if (prev == nullptr) {
                buckets[idx] = cur->next;
            } else {
                prev->next = cur->next;
            }
            delete cur;
            count--;
            safeCopy(errMsg, "OK", errLen);
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    safeCopy(errMsg, "NOT FOUND: Patient ID does not exist in Hash Table.", errLen);
    return false;
}

Patient* PatientHashTable::search(int id) {
    int idx = hashFunction(id);
    HashNode* cur = buckets[idx];
    while (cur != nullptr) {
        if (cur->data.id == id) {
            return &(cur->data);
        }
        cur = cur->next;
    }
    return nullptr;
}

const Patient* PatientHashTable::search(int id) const {
    int idx = hashFunction(id);
    HashNode* cur = buckets[idx];
    while (cur != nullptr) {
        if (cur->data.id == id) {
            return &(cur->data);
        }
        cur = cur->next;
    }
    return nullptr;
}

bool PatientHashTable::update(int id, const Patient& updated, char* errMsg, int errLen) {
    if (isEmpty()) {
        safeCopy(errMsg, "EMPTY: Patient Hash Table is empty.", errLen);
        return false;
    }
    Patient* existing = search(id);
    if (!existing) {
        safeCopy(errMsg, "NOT FOUND: Patient ID not found in Hash Table.", errLen);
        return false;
    }
    *existing = updated;
    existing->id = id; // Preserve primary key
    safeCopy(errMsg, "OK", errLen);
    return true;
}

bool PatientHashTable::updateStatus(int id, int newStatus, const char* wardOrNotes, char* errMsg, int errLen) {
    if (isEmpty()) {
        safeCopy(errMsg, "EMPTY: Patient Hash Table is empty.", errLen);
        return false;
    }
    Patient* existing = search(id);
    if (!existing) {
        safeCopy(errMsg, "NOT FOUND: Patient ID not found in Hash Table.", errLen);
        return false;
    }
    existing->status = newStatus;
    if (wardOrNotes && wardOrNotes[0] != '\0') {
        safeCopy(existing->wardOrNotes, wardOrNotes, sizeof(existing->wardOrNotes));
    }
    safeCopy(errMsg, "OK", errLen);
    return true;
}

void PatientHashTable::traverse(Patient* outArray, int& outCount) const {
    outCount = 0;
    for (int i = 0; i < numBuckets; i++) {
        HashNode* cur = buckets[i];
        while (cur != nullptr) {
            outArray[outCount++] = cur->data;
            cur = cur->next;
        }
    }
}

void PatientHashTable::getNonEmptyBuckets(BucketSummary* outBuckets, int& outBucketCount) const {
    outBucketCount = 0;
    for (int i = 0; i < numBuckets; i++) {
        int len = 0;
        HashNode* cur = buckets[i];
        while (cur != nullptr) {
            len++;
            cur = cur->next;
        }
        if (len > 0) {
            outBuckets[outBucketCount].bucketIdx = i;
            outBuckets[outBucketCount].chainLength = len;
            outBucketCount++;
        }
    }
}

void PatientHashTable::clear() {
    for (int i = 0; i < numBuckets; i++) {
        HashNode* cur = buckets[i];
        while (cur != nullptr) {
            HashNode* next = cur->next;
            delete cur;
            cur = next;
        }
        buckets[i] = nullptr;
    }
    count = 0;
}

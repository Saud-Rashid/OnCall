#include "NormalQueue.h"

NormalQueue::NormalQueue(int maxCapacity) {
    capacity = (maxCapacity > 0) ? maxCapacity : 50;
    data = new Patient[capacity];
    frontIdx = 0;
    rearIdx = -1;
    count = 0;
}

NormalQueue::~NormalQueue() {
    delete[] data;
    data = nullptr;
    count = 0;
}

bool NormalQueue::enqueue(const Patient& p, char* errMsg, int errLen) {
    if (isFull()) {
        safeCopy(errMsg, "OVERFLOW: OPD Circular Queue is full. Cannot enqueue more patients.", errLen);
        return false;
    }
    if (search(p.id) != -1) {
        safeCopy(errMsg, "DUPLICATE: Patient ID already exists in OPD Queue.", errLen);
        return false;
    }
    rearIdx = (rearIdx + 1) % capacity;
    data[rearIdx] = p;
    count++;
    safeCopy(errMsg, "OK", errLen);
    return true;
}

bool NormalQueue::dequeue(Patient& out, char* errMsg, int errLen) {
    if (isEmpty()) {
        safeCopy(errMsg, "UNDERFLOW: OPD Circular Queue is empty. No patients waiting.", errLen);
        return false;
    }
    out = data[frontIdx];
    frontIdx = (frontIdx + 1) % capacity;
    count--;
    if (count == 0) {
        frontIdx = 0;
        rearIdx = -1;
    }
    safeCopy(errMsg, "OK", errLen);
    return true;
}

bool NormalQueue::deleteById(int id, Patient* removedOut, char* errMsg, int errLen) {
    if (isEmpty()) {
        safeCopy(errMsg, "UNDERFLOW: OPD Circular Queue is empty.", errLen);
        return false;
    }
    int offset = search(id);
    if (offset == -1) {
        safeCopy(errMsg, "NOT FOUND: Patient ID not found in OPD Queue.", errLen);
        return false;
    }
    int targetIdx = (frontIdx + offset) % capacity;
    if (removedOut) {
        *removedOut = data[targetIdx];
    }

    // Shift subsequent elements one step forward (towards front) in circular order
    for (int i = offset; i < count - 1; i++) {
        int cur = (frontIdx + i) % capacity;
        int nxt = (frontIdx + i + 1) % capacity;
        data[cur] = data[nxt];
    }
    count--;
    if (count == 0) {
        frontIdx = 0;
        rearIdx = -1;
    } else {
        rearIdx = (frontIdx + count - 1) % capacity;
    }
    safeCopy(errMsg, "OK", errLen);
    return true;
}

bool NormalQueue::peekFront(Patient& out, char* errMsg, int errLen) const {
    if (isEmpty()) {
        safeCopy(errMsg, "EMPTY: OPD Circular Queue is empty.", errLen);
        return false;
    }
    out = data[frontIdx];
    safeCopy(errMsg, "OK", errLen);
    return true;
}

int NormalQueue::search(int id, Patient* out) const {
    for (int i = 0; i < count; i++) {
        int idx = (frontIdx + i) % capacity;
        if (data[idx].id == id) {
            if (out) *out = data[idx];
            return i;
        }
    }
    return -1;
}

bool NormalQueue::update(int id, int newSeverity, const char* newCondition, char* errMsg, int errLen) {
    if (isEmpty()) {
        safeCopy(errMsg, "EMPTY: OPD Circular Queue is empty.", errLen);
        return false;
    }
    int offset = search(id);
    if (offset == -1) {
        safeCopy(errMsg, "NOT FOUND: Patient ID not found in OPD Queue.", errLen);
        return false;
    }
    if (newSeverity < SEV_CRITICAL || newSeverity > SEV_ROUTINE) {
        safeCopy(errMsg, "INVALID: Severity must be between 1 and 5.", errLen);
        return false;
    }
    int idx = (frontIdx + offset) % capacity;
    data[idx].severity = newSeverity;
    if (newCondition && newCondition[0] != '\0') {
        safeCopy(data[idx].condition, newCondition, sizeof(data[idx].condition));
    }
    safeCopy(errMsg, "OK", errLen);
    return true;
}

void NormalQueue::traverse(Patient* outArray, int& outCount) const {
    outCount = count;
    for (int i = 0; i < count; i++) {
        int idx = (frontIdx + i) % capacity;
        outArray[i] = data[idx];
    }
}

void NormalQueue::clear() {
    frontIdx = 0;
    rearIdx = -1;
    count = 0;
}

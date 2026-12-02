#include "EmergencyHeap.h"

EmergencyHeap::EmergencyHeap(int maxCapacity) {
    capacity = (maxCapacity > 0) ? maxCapacity : 50;
    heap = new Patient[capacity];
    size = 0;
}

EmergencyHeap::~EmergencyHeap() {
    delete[] heap;
    heap = nullptr;
    size = 0;
}

bool EmergencyHeap::hasHigherPriority(const Patient& a, const Patient& b) const {
    if (a.severity != b.severity) {
        return a.severity < b.severity; // Lower severity value = more critical
    }
    return a.arrivalSeq < b.arrivalSeq; // FIFO tie-breaker
}

void EmergencyHeap::swapNodes(int i, int j) {
    Patient temp = heap[i];
    heap[i] = heap[j];
    heap[j] = temp;
}

void EmergencyHeap::heapifyUp(int idx) {
    while (idx > 0) {
        int parent = (idx - 1) / 2;
        if (hasHigherPriority(heap[idx], heap[parent])) {
            swapNodes(idx, parent);
            idx = parent;
        } else {
            break;
        }
    }
}

void EmergencyHeap::heapifyDown(int idx) {
    while (true) {
        int left = 2 * idx + 1;
        int right = 2 * idx + 2;
        int best = idx;

        if (left < size && hasHigherPriority(heap[left], heap[best])) {
            best = left;
        }
        if (right < size && hasHigherPriority(heap[right], heap[best])) {
            best = right;
        }
        if (best != idx) {
            swapNodes(idx, best);
            idx = best;
        } else {
            break;
        }
    }
}

bool EmergencyHeap::insert(const Patient& p, char* errMsg, int errLen) {
    if (isFull()) {
        safeCopy(errMsg, "OVERFLOW: Emergency Heap is full. Cannot admit more ER patients.", errLen);
        return false;
    }
    if (search(p.id) != -1) {
        safeCopy(errMsg, "DUPLICATE: Patient ID already exists in Emergency Heap.", errLen);
        return false;
    }
    heap[size] = p;
    heapifyUp(size);
    size++;
    safeCopy(errMsg, "OK", errLen);
    return true;
}

bool EmergencyHeap::extractMin(Patient& out, char* errMsg, int errLen) {
    if (isEmpty()) {
        safeCopy(errMsg, "UNDERFLOW: Emergency Heap is empty. No emergency patients waiting.", errLen);
        return false;
    }
    out = heap[0];
    size--;
    if (size > 0) {
        heap[0] = heap[size];
        heapifyDown(0);
    }
    safeCopy(errMsg, "OK", errLen);
    return true;
}

bool EmergencyHeap::deleteById(int id, Patient* removedOut, char* errMsg, int errLen) {
    if (isEmpty()) {
        safeCopy(errMsg, "UNDERFLOW: Emergency Heap is empty.", errLen);
        return false;
    }
    int idx = search(id);
    if (idx == -1) {
        safeCopy(errMsg, "NOT FOUND: Patient ID not found in Emergency Heap.", errLen);
        return false;
    }
    if (removedOut) {
        *removedOut = heap[idx];
    }
    size--;
    if (idx < size) {
        heap[idx] = heap[size];
        // Restore heap property in whichever direction needed
        int parent = (idx - 1) / 2;
        if (idx > 0 && hasHigherPriority(heap[idx], heap[parent])) {
            heapifyUp(idx);
        } else {
            heapifyDown(idx);
        }
    }
    safeCopy(errMsg, "OK", errLen);
    return true;
}

bool EmergencyHeap::peekMin(Patient& out, char* errMsg, int errLen) const {
    if (isEmpty()) {
        safeCopy(errMsg, "EMPTY: Emergency Heap is empty.", errLen);
        return false;
    }
    out = heap[0];
    safeCopy(errMsg, "OK", errLen);
    return true;
}

int EmergencyHeap::search(int id, Patient* out) const {
    for (int i = 0; i < size; i++) {
        if (heap[i].id == id) {
            if (out) *out = heap[i];
            return i;
        }
    }
    return -1;
}

bool EmergencyHeap::update(int id, int newSeverity, const char* newCondition, char* errMsg, int errLen) {
    if (isEmpty()) {
        safeCopy(errMsg, "EMPTY: Emergency Heap is empty.", errLen);
        return false;
    }
    int idx = search(id);
    if (idx == -1) {
        safeCopy(errMsg, "NOT FOUND: Patient ID not found in Emergency Heap.", errLen);
        return false;
    }
    if (newSeverity < SEV_CRITICAL || newSeverity > SEV_ROUTINE) {
        safeCopy(errMsg, "INVALID: Severity must be between 1 and 5.", errLen);
        return false;
    }

    int oldSeverity = heap[idx].severity;
    heap[idx].severity = newSeverity;
    if (newCondition && newCondition[0] != '\0') {
        safeCopy(heap[idx].condition, newCondition, sizeof(heap[idx].condition));
    }

    if (newSeverity < oldSeverity) {
        heapifyUp(idx);
    } else if (newSeverity > oldSeverity) {
        heapifyDown(idx);
    }
    safeCopy(errMsg, "OK", errLen);
    return true;
}

void EmergencyHeap::traverseLevelOrder(Patient* outArray, int& outCount) const {
    outCount = size;
    for (int i = 0; i < size; i++) {
        outArray[i] = heap[i];
    }
}

void EmergencyHeap::traverseSorted(Patient* outArray, int& outCount) const {
    // Non-destructive sorted view using a temporary copy of the heap array
    outCount = 0;
    if (size == 0) return;

    EmergencyHeap temp(capacity);
    for (int i = 0; i < size; i++) {
        temp.heap[i] = heap[i];
    }
    temp.size = size;

    Patient p;
    while (!temp.isEmpty()) {
        temp.extractMin(p);
        outArray[outCount++] = p;
    }
}

void EmergencyHeap::clear() {
    size = 0;
}

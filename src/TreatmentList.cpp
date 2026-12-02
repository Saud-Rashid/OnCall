#include "TreatmentList.h"

TreatmentList::TreatmentList(int maxRecords) {
    head = nullptr;
    tail = nullptr;
    count = 0;
    maxCapacity = (maxRecords > 0) ? maxRecords : 200;
}

TreatmentList::~TreatmentList() {
    clear();
}

bool TreatmentList::insertTail(const Patient& p, char* errMsg, int errLen) {
    if (isFull()) {
        safeCopy(errMsg, "OVERFLOW: Treatment Doubly Linked List reached max capacity.", errLen);
        return false;
    }
    if (searchNode(p.id) != nullptr) {
        safeCopy(errMsg, "DUPLICATE: Patient ID already in Treatment List.", errLen);
        return false;
    }
    DLLNode* node = new DLLNode(p);
    if (head == nullptr) {
        head = tail = node;
    } else {
        tail->next = node;
        node->prev = tail;
        tail = node;
    }
    count++;
    safeCopy(errMsg, "OK", errLen);
    return true;
}

bool TreatmentList::deleteById(int id, Patient* removedOut, char* errMsg, int errLen) {
    if (isEmpty()) {
        safeCopy(errMsg, "UNDERFLOW: Treatment Doubly Linked List is empty.", errLen);
        return false;
    }
    DLLNode* target = searchNode(id);
    if (target == nullptr) {
        safeCopy(errMsg, "NOT FOUND: Patient ID not found in Treatment List.", errLen);
        return false;
    }
    if (removedOut) {
        *removedOut = target->data;
    }

    if (target->prev != nullptr) {
        target->prev->next = target->next;
    } else {
        head = target->next;
    }

    if (target->next != nullptr) {
        target->next->prev = target->prev;
    } else {
        tail = target->prev;
    }

    delete target;
    count--;
    safeCopy(errMsg, "OK", errLen);
    return true;
}

DLLNode* TreatmentList::searchNode(int id) {
    DLLNode* cur = head;
    while (cur != nullptr) {
        if (cur->data.id == id) {
            return cur;
        }
        cur = cur->next;
    }
    return nullptr;
}

const DLLNode* TreatmentList::searchNode(int id) const {
    const DLLNode* cur = head;
    while (cur != nullptr) {
        if (cur->data.id == id) {
            return cur;
        }
        cur = cur->next;
    }
    return nullptr;
}

bool TreatmentList::search(int id, Patient* out) const {
    const DLLNode* node = searchNode(id);
    if (!node) return false;
    if (out) *out = node->data;
    return true;
}

bool TreatmentList::update(int id, int newStatus, const char* wardOrNotes, char* errMsg, int errLen) {
    if (isEmpty()) {
        safeCopy(errMsg, "EMPTY: Treatment Doubly Linked List is empty.", errLen);
        return false;
    }
    DLLNode* node = searchNode(id);
    if (!node) {
        safeCopy(errMsg, "NOT FOUND: Patient ID not found in Treatment List.", errLen);
        return false;
    }
    node->data.status = newStatus;
    if (wardOrNotes && wardOrNotes[0] != '\0') {
        safeCopy(node->data.wardOrNotes, wardOrNotes, sizeof(node->data.wardOrNotes));
    }
    safeCopy(errMsg, "OK", errLen);
    return true;
}

void TreatmentList::traverseForward(Patient* outArray, int& outCount) const {
    outCount = 0;
    const DLLNode* cur = head;
    while (cur != nullptr) {
        outArray[outCount++] = cur->data;
        cur = cur->next;
    }
}

void TreatmentList::traverseBackward(Patient* outArray, int& outCount) const {
    outCount = 0;
    const DLLNode* cur = tail;
    while (cur != nullptr) {
        outArray[outCount++] = cur->data;
        cur = cur->prev;
    }
}

void TreatmentList::clear() {
    DLLNode* cur = head;
    while (cur != nullptr) {
        DLLNode* next = cur->next;
        delete cur;
        cur = next;
    }
    head = nullptr;
    tail = nullptr;
    count = 0;
}

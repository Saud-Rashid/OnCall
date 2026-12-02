#include "UndoStack.h"

UndoStack::UndoStack(int maxCapacity) {
    capacity = (maxCapacity > 0) ? maxCapacity : 64;
    stackArr = new ActionRecord[capacity];
    topIdx = -1;
}

UndoStack::~UndoStack() {
    delete[] stackArr;
    stackArr = nullptr;
    topIdx = -1;
}

bool UndoStack::push(const ActionRecord& rec, char* errMsg, int errLen) {
    if (isFull()) {
        safeCopy(errMsg, "OVERFLOW: Undo Stack is full.", errLen);
        return false;
    }
    stackArr[++topIdx] = rec;
    safeCopy(errMsg, "OK", errLen);
    return true;
}

bool UndoStack::pop(ActionRecord& out, char* errMsg, int errLen) {
    if (isEmpty()) {
        safeCopy(errMsg, "UNDERFLOW: Undo Stack is empty. Nothing to undo.", errLen);
        return false;
    }
    out = stackArr[topIdx--];
    safeCopy(errMsg, "OK", errLen);
    return true;
}

bool UndoStack::deleteByActionId(int actionId, ActionRecord* removedOut, char* errMsg, int errLen) {
    if (isEmpty()) {
        safeCopy(errMsg, "UNDERFLOW: Undo Stack is empty.", errLen);
        return false;
    }
    int found = searchByActionId(actionId);
    if (found == -1) {
        safeCopy(errMsg, "NOT FOUND: Action ID not found in Undo Stack.", errLen);
        return false;
    }
    if (removedOut) {
        *removedOut = stackArr[found];
    }
    for (int i = found; i < topIdx; i++) {
        stackArr[i] = stackArr[i + 1];
    }
    topIdx--;
    safeCopy(errMsg, "OK", errLen);
    return true;
}

bool UndoStack::peek(ActionRecord& out, char* errMsg, int errLen) const {
    if (isEmpty()) {
        safeCopy(errMsg, "EMPTY: Undo Stack is empty.", errLen);
        return false;
    }
    out = stackArr[topIdx];
    safeCopy(errMsg, "OK", errLen);
    return true;
}

int UndoStack::searchByPatientId(int patientId, ActionRecord* out) const {
    for (int i = topIdx; i >= 0; i--) {
        if (stackArr[i].afterState.id == patientId || stackArr[i].beforeState.id == patientId) {
            if (out) *out = stackArr[i];
            return i;
        }
    }
    return -1;
}

int UndoStack::searchByActionId(int actionId, ActionRecord* out) const {
    for (int i = topIdx; i >= 0; i--) {
        if (stackArr[i].actionId == actionId) {
            if (out) *out = stackArr[i];
            return i;
        }
    }
    return -1;
}

bool UndoStack::updateSummary(int actionId, const char* newSummary, char* errMsg, int errLen) {
    if (isEmpty()) {
        safeCopy(errMsg, "EMPTY: Undo Stack is empty.", errLen);
        return false;
    }
    int idx = searchByActionId(actionId);
    if (idx == -1) {
        safeCopy(errMsg, "NOT FOUND: Action ID not found in Undo Stack.", errLen);
        return false;
    }
    safeCopy(stackArr[idx].summary, newSummary, sizeof(stackArr[idx].summary));
    safeCopy(errMsg, "OK", errLen);
    return true;
}

void UndoStack::traverseTopToBottom(ActionRecord* outArray, int& outCount) const {
    outCount = 0;
    for (int i = topIdx; i >= 0; i--) {
        outArray[outCount++] = stackArr[i];
    }
}

void UndoStack::clear() {
    topIdx = -1;
}

#ifndef UNDO_STACK_H
#define UNDO_STACK_H

#include "Patient.h"

enum ActionType {
    ACT_REGISTER = 1,
    ACT_DISPATCH = 2,
    ACT_UPDATE_SEV = 3,
    ACT_DISCHARGE = 4,
    ACT_CANCEL = 5
};

struct ActionRecord {
    int actionId;
    int type;               // ActionType
    Patient beforeState;    // Snapshot before action
    Patient afterState;     // Snapshot after action
    char summary[128];

    ActionRecord() : actionId(0), type(0) {
        summary[0] = '\0';
    }
};

/**
 * Array-based Stack (LIFO) for Undoing Recent Triage/Queue Operations.
 * Supports O(1) push/pop and full insert/delete/search/update/traverse operations.
 *
 * Implemented from scratch using a raw dynamically allocated array (no STL).
 */
class UndoStack {
private:
    ActionRecord* stackArr;
    int capacity;
    int topIdx;

public:
    explicit UndoStack(int maxCapacity = 64);
    ~UndoStack();

    UndoStack(const UndoStack&) = delete;
    UndoStack& operator=(const UndoStack&) = delete;

    bool isEmpty() const { return topIdx == -1; }
    bool isFull() const { return topIdx >= capacity - 1; }
    int getSize() const { return topIdx + 1; }
    int getCapacity() const { return capacity; }

    // Core DS Operations (Requirement #4)
    // 1. Insert (Push): O(1)
    bool push(const ActionRecord& rec, char* errMsg = nullptr, int errLen = 0);

    // 2. Delete (Pop: O(1), Delete by actionId: O(n))
    bool pop(ActionRecord& out, char* errMsg = nullptr, int errLen = 0);
    bool deleteByActionId(int actionId, ActionRecord* removedOut = nullptr, char* errMsg = nullptr, int errLen = 0);

    // Peek top: O(1)
    bool peek(ActionRecord& out, char* errMsg = nullptr, int errLen = 0) const;

    // 3. Search by patientId or actionId: O(n)
    int searchByPatientId(int patientId, ActionRecord* out = nullptr) const;
    int searchByActionId(int actionId, ActionRecord* out = nullptr) const;

    // 4. Update summary note by actionId: O(n)
    bool updateSummary(int actionId, const char* newSummary, char* errMsg = nullptr, int errLen = 0);

    // 5. Traverse top-to-bottom: O(n)
    void traverseTopToBottom(ActionRecord* outArray, int& outCount) const;
    void clear();
};

#endif // UNDO_STACK_H

#include "HospitalSystem.h"

HospitalSystem::HospitalSystem(int erCap, int opdCap, int hashBuckets, int maxPatients, int stackCap)
    : erHeap(erCap),
      opdQueue(opdCap),
      registry(hashBuckets, maxPatients),
      treatmentLog(maxPatients),
      undoStack(stackCap),
      arrivalCounter(1),
      nextActionId(1),
      nextAutoId(1001) {}

void HospitalSystem::pushUndo(int type, const Patient& beforeP, const Patient& afterP, const char* summary) {
    ActionRecord rec;
    rec.actionId = nextActionId++;
    rec.type = type;
    rec.beforeState = beforeP;
    rec.afterState = afterP;
    safeCopy(rec.summary, summary, sizeof(rec.summary));

    // If undo stack is full, discard oldest bottom entry by shifting or just let push handle gracefully
    char dummy[64];
    if (undoStack.isFull()) {
        // Keep stack bounded without failing the main medical operation
        ActionRecord oldest;
        ActionRecord* temp = new ActionRecord[undoStack.getCapacity()];
        int cnt = 0;
        undoStack.traverseTopToBottom(temp, cnt);
        undoStack.clear();
        for (int i = cnt - 2; i >= 0; i--) {
            undoStack.push(temp[i], dummy, sizeof(dummy));
        }
        delete[] temp;
    }
    undoStack.push(rec, dummy, sizeof(dummy));
}

bool HospitalSystem::registerPatient(int id, const char* name, int age, const char* contact,
                                     const char* condition, int severity, Patient* outPatient,
                                     char* msg, int msgLen) {
    if (id <= 0) {
        safeCopy(msg, "INVALID: Patient ID must be > 0.", msgLen);
        return false;
    }
    if (!name || name[0] == '\0') {
        safeCopy(msg, "INVALID: Patient name cannot be empty.", msgLen);
        return false;
    }
    if (age < 0 || age > 130) {
        safeCopy(msg, "INVALID: Patient age must be between 0 and 130.", msgLen);
        return false;
    }
    if (severity < SEV_CRITICAL || severity > SEV_ROUTINE) {
        safeCopy(msg, "INVALID: Severity must be 1 (Critical) to 5 (Routine).", msgLen);
        return false;
    }
    if (registry.search(id) != nullptr) {
        safeCopy(msg, "DUPLICATE: Patient ID already exists in Master Registry.", msgLen);
        return false;
    }
    if (registry.isFull()) {
        safeCopy(msg, "OVERFLOW: Master Patient Hash Table is full.", msgLen);
        return false;
    }

    Patient p;
    p.id = id;
    safeCopy(p.name, name, sizeof(p.name));
    p.age = age;
    safeCopy(p.contact, contact ? contact : "N/A", sizeof(p.contact));
    safeCopy(p.condition, (condition && condition[0]) ? condition : "General Checkup", sizeof(p.condition));
    p.severity = severity;
    p.arrivalSeq = arrivalCounter++;

    char errBuf[128];
    if (severity <= SEV_MODERATE) {
        if (erHeap.isFull()) {
            safeCopy(msg, "OVERFLOW: Emergency Heap is full. Cannot admit ER patient.", msgLen);
            return false;
        }
        p.status = STATUS_WAITING_ER;
        safeCopy(p.wardOrNotes, "Emergency Triage", sizeof(p.wardOrNotes));
        if (!erHeap.insert(p, errBuf, sizeof(errBuf))) {
            safeCopy(msg, errBuf, msgLen);
            return false;
        }
    } else {
        if (opdQueue.isFull()) {
            safeCopy(msg, "OVERFLOW: OPD Circular Queue is full. Cannot enqueue patient.", msgLen);
            return false;
        }
        p.status = STATUS_WAITING_OPD;
        safeCopy(p.wardOrNotes, "OPD Waiting Room", sizeof(p.wardOrNotes));
        if (!opdQueue.enqueue(p, errBuf, sizeof(errBuf))) {
            safeCopy(msg, errBuf, msgLen);
            return false;
        }
    }

    if (!registry.insert(p, errBuf, sizeof(errBuf))) {
        // Rollback queue insertion if registry insert failed
        if (p.status == STATUS_WAITING_ER) erHeap.deleteById(p.id);
        else opdQueue.deleteById(p.id);
        safeCopy(msg, errBuf, msgLen);
        return false;
    }

    if (id >= nextAutoId) {
        nextAutoId = id + 1;
    }

    char summary[128];
    std::snprintf(summary, sizeof(summary), "Registered #%d (%s) -> %s",
                  p.id, p.name, (p.status == STATUS_WAITING_ER) ? "ER Min-Heap" : "OPD Circular Queue");
    pushUndo(ACT_REGISTER, Patient(), p, summary);

    if (outPatient) *outPatient = p;
    std::snprintf(msg, msgLen, "Registered patient #%d (%s) into %s.",
                  p.id, p.name, (p.status == STATUS_WAITING_ER) ? "Emergency Min-Heap" : "OPD Circular Queue");
    return true;
}

bool HospitalSystem::callNextPatient(const char* wardName, Patient* outPatient, char* msg, int msgLen) {
    Patient p;
    char errBuf[128];
    bool fromER = false;

    if (!erHeap.isEmpty()) {
        if (!erHeap.extractMin(p, errBuf, sizeof(errBuf))) {
            safeCopy(msg, errBuf, msgLen);
            return false;
        }
        fromER = true;
    } else if (!opdQueue.isEmpty()) {
        if (!opdQueue.dequeue(p, errBuf, sizeof(errBuf))) {
            safeCopy(msg, errBuf, msgLen);
            return false;
        }
    } else {
        safeCopy(msg, "UNDERFLOW: Both Emergency Heap and OPD Queue are empty. No patients waiting.", msgLen);
        return false;
    }

    Patient beforeState = p;
    p.status = STATUS_IN_TREATMENT;
    const char* assignedWard = (wardName && wardName[0] != '\0')
                                   ? wardName
                                   : (fromER ? "ER Trauma Bay" : "OPD Room 1");
    safeCopy(p.wardOrNotes, assignedWard, sizeof(p.wardOrNotes));

    if (!treatmentLog.insertTail(p, errBuf, sizeof(errBuf))) {
        // Restore to original queue if treatment list is full
        if (fromER) erHeap.insert(beforeState);
        else opdQueue.enqueue(beforeState);
        safeCopy(msg, errBuf, msgLen);
        return false;
    }

    registry.updateStatus(p.id, STATUS_IN_TREATMENT, assignedWard);

    char summary[128];
    std::snprintf(summary, sizeof(summary), "Dispatched #%d (%s) from %s -> %s",
                  p.id, p.name, fromER ? "ER Heap" : "OPD Queue", assignedWard);
    pushUndo(ACT_DISPATCH, beforeState, p, summary);

    if (outPatient) *outPatient = p;
    std::snprintf(msg, msgLen, "Dispatched #%d (%s, %s) from %s to %s.",
                  p.id, p.name, severityLabel(p.severity),
                  fromER ? "Emergency Min-Heap" : "OPD Circular Queue", assignedWard);
    return true;
}

bool HospitalSystem::updatePatientSeverity(int id, int newSeverity, const char* newCondition,
                                           char* msg, int msgLen) {
    if (newSeverity < SEV_CRITICAL || newSeverity > SEV_ROUTINE) {
        safeCopy(msg, "INVALID: Severity must be between 1 and 5.", msgLen);
        return false;
    }
    Patient* existing = registry.search(id);
    if (!existing) {
        safeCopy(msg, "NOT FOUND: Patient ID not found in Master Registry.", msgLen);
        return false;
    }
    if (existing->status != STATUS_WAITING_ER && existing->status != STATUS_WAITING_OPD) {
        safeCopy(msg, "INVALID STATE: Only waiting patients can have triage priority updated.", msgLen);
        return false;
    }

    Patient beforeState = *existing;
    Patient updated = *existing;
    updated.severity = newSeverity;
    if (newCondition && newCondition[0] != '\0') {
        safeCopy(updated.condition, newCondition, sizeof(updated.condition));
    }

    char errBuf[128];
    bool wasER = (existing->status == STATUS_WAITING_ER);
    bool wantER = (newSeverity <= SEV_MODERATE);

    if (wasER && wantER) {
        if (!erHeap.update(id, newSeverity, newCondition, errBuf, sizeof(errBuf))) {
            safeCopy(msg, errBuf, msgLen);
            return false;
        }
    } else if (!wasER && !wantER) {
        if (!opdQueue.update(id, newSeverity, newCondition, errBuf, sizeof(errBuf))) {
            safeCopy(msg, errBuf, msgLen);
            return false;
        }
    } else if (!wasER && wantER) {
        // Promote from OPD Circular Queue -> Emergency Min-Heap
        if (erHeap.isFull()) {
            safeCopy(msg, "OVERFLOW: Cannot promote to Emergency Heap because it is full.", msgLen);
            return false;
        }
        if (!opdQueue.deleteById(id, nullptr, errBuf, sizeof(errBuf))) {
            safeCopy(msg, errBuf, msgLen);
            return false;
        }
        updated.status = STATUS_WAITING_ER;
        safeCopy(updated.wardOrNotes, "Promoted to ER Triage", sizeof(updated.wardOrNotes));
        erHeap.insert(updated);
    } else {
        // Downgrade from Emergency Min-Heap -> OPD Circular Queue
        if (opdQueue.isFull()) {
            safeCopy(msg, "OVERFLOW: Cannot move to OPD Queue because it is full.", msgLen);
            return false;
        }
        if (!erHeap.deleteById(id, nullptr, errBuf, sizeof(errBuf))) {
            safeCopy(msg, errBuf, msgLen);
            return false;
        }
        updated.status = STATUS_WAITING_OPD;
        safeCopy(updated.wardOrNotes, "Moved to OPD Queue", sizeof(updated.wardOrNotes));
        opdQueue.enqueue(updated);
    }

    registry.update(id, updated);

    char summary[128];
    std::snprintf(summary, sizeof(summary), "Updated #%d severity %d -> %d",
                  id, beforeState.severity, updated.severity);
    pushUndo(ACT_UPDATE_SEV, beforeState, updated, summary);

    std::snprintf(msg, msgLen, "Updated patient #%d (%s) to severity %s.",
                  id, updated.name, severityLabel(updated.severity));
    return true;
}

bool HospitalSystem::dischargePatient(int id, const char* dischargeNotes, char* msg, int msgLen) {
    Patient* existing = registry.search(id);
    if (!existing) {
        safeCopy(msg, "NOT FOUND: Patient ID not found in Master Registry.", msgLen);
        return false;
    }
    if (existing->status != STATUS_IN_TREATMENT) {
        safeCopy(msg, "INVALID STATE: Patient must be In Treatment to be discharged.", msgLen);
        return false;
    }

    Patient beforeState = *existing;
    const char* notes = (dischargeNotes && dischargeNotes[0] != '\0') ? dischargeNotes : "Recovered / Discharged";
    char errBuf[128];
    if (!treatmentLog.update(id, STATUS_DISCHARGED, notes, errBuf, sizeof(errBuf))) {
        safeCopy(msg, errBuf, msgLen);
        return false;
    }
    registry.updateStatus(id, STATUS_DISCHARGED, notes);

    Patient afterState = *registry.search(id);
    char summary[128];
    std::snprintf(summary, sizeof(summary), "Discharged #%d (%s)", id, afterState.name);
    pushUndo(ACT_DISCHARGE, beforeState, afterState, summary);

    std::snprintf(msg, msgLen, "Patient #%d (%s) discharged (%s).", id, afterState.name, notes);
    return true;
}

bool HospitalSystem::cancelOrDeletePatient(int id, char* msg, int msgLen) {
    Patient* existing = registry.search(id);
    if (!existing) {
        safeCopy(msg, "NOT FOUND: Patient ID not found in Master Registry.", msgLen);
        return false;
    }

    Patient beforeState = *existing;
    char errBuf[128];
    if (existing->status == STATUS_WAITING_ER) {
        erHeap.deleteById(id, nullptr, errBuf, sizeof(errBuf));
    } else if (existing->status == STATUS_WAITING_OPD) {
        opdQueue.deleteById(id, nullptr, errBuf, sizeof(errBuf));
    } else if (existing->status == STATUS_IN_TREATMENT || existing->status == STATUS_DISCHARGED) {
        treatmentLog.deleteById(id, nullptr, errBuf, sizeof(errBuf));
    }

    if (!registry.remove(id, nullptr, errBuf, sizeof(errBuf))) {
        safeCopy(msg, errBuf, msgLen);
        return false;
    }

    Patient afterEmpty;
    afterEmpty.id = id;
    afterEmpty.status = STATUS_CANCELLED;
    char summary[128];
    std::snprintf(summary, sizeof(summary), "Removed #%d (%s) from system", id, beforeState.name);
    pushUndo(ACT_CANCEL, beforeState, afterEmpty, summary);

    std::snprintf(msg, msgLen, "Removed patient #%d (%s) from all structures.", id, beforeState.name);
    return true;
}

bool HospitalSystem::undoLastAction(char* msg, int msgLen) {
    if (undoStack.isEmpty()) {
        safeCopy(msg, "UNDERFLOW: Undo Stack is empty. No action to reverse.", msgLen);
        return false;
    }

    ActionRecord rec;
    char errBuf[128];
    undoStack.pop(rec, errBuf, sizeof(errBuf));

    switch (rec.type) {
        case ACT_REGISTER: {
            int id = rec.afterState.id;
            if (rec.afterState.status == STATUS_WAITING_ER) {
                erHeap.deleteById(id);
            } else if (rec.afterState.status == STATUS_WAITING_OPD) {
                opdQueue.deleteById(id);
            }
            registry.remove(id);
            std::snprintf(msg, msgLen, "Undid registration of patient #%d (%s).", id, rec.afterState.name);
            return true;
        }
        case ACT_DISPATCH: {
            int id = rec.beforeState.id;
            treatmentLog.deleteById(id);
            if (rec.beforeState.status == STATUS_WAITING_ER) {
                erHeap.insert(rec.beforeState);
            } else {
                opdQueue.enqueue(rec.beforeState);
            }
            registry.update(id, rec.beforeState);
            std::snprintf(msg, msgLen, "Undid dispatch of patient #%d (%s); returned to waiting queue.",
                          id, rec.beforeState.name);
            return true;
        }
        case ACT_UPDATE_SEV: {
            int id = rec.beforeState.id;
            bool wasER = (rec.beforeState.status == STATUS_WAITING_ER);
            bool nowER = (rec.afterState.status == STATUS_WAITING_ER);
            if (nowER && wasER) {
                erHeap.update(id, rec.beforeState.severity, rec.beforeState.condition);
            } else if (!nowER && !wasER) {
                opdQueue.update(id, rec.beforeState.severity, rec.beforeState.condition);
            } else if (nowER && !wasER) {
                erHeap.deleteById(id);
                opdQueue.enqueue(rec.beforeState);
            } else {
                opdQueue.deleteById(id);
                erHeap.insert(rec.beforeState);
            }
            registry.update(id, rec.beforeState);
            std::snprintf(msg, msgLen, "Undid severity update for #%d (%s) -> restored severity %d.",
                          id, rec.beforeState.name, rec.beforeState.severity);
            return true;
        }
        case ACT_DISCHARGE: {
            int id = rec.beforeState.id;
            treatmentLog.update(id, STATUS_IN_TREATMENT, rec.beforeState.wardOrNotes);
            registry.update(id, rec.beforeState);
            std::snprintf(msg, msgLen, "Undid discharge of #%d (%s); restored to In Treatment.",
                          id, rec.beforeState.name);
            return true;
        }
        case ACT_CANCEL: {
            Patient restored = rec.beforeState;
            if (restored.status == STATUS_WAITING_ER) {
                erHeap.insert(restored);
            } else if (restored.status == STATUS_WAITING_OPD) {
                opdQueue.enqueue(restored);
            } else if (restored.status == STATUS_IN_TREATMENT || restored.status == STATUS_DISCHARGED) {
                treatmentLog.insertTail(restored);
            }
            registry.insert(restored);
            std::snprintf(msg, msgLen, "Undid removal of #%d (%s); restored to %s.",
                          restored.id, restored.name, statusLabel(restored.status));
            return true;
        }
        default:
            safeCopy(msg, "ERROR: Unknown action record in Undo Stack.", msgLen);
            return false;
    }
}

const Patient* HospitalSystem::findPatient(int id, char* locationOut, int locLen) const {
    const Patient* p = registry.search(id);
    if (!p) {
        if (locationOut) safeCopy(locationOut, "Not Found", locLen);
        return nullptr;
    }
    if (locationOut) {
        int bucket = registry.getBucketIndex(id);
        int heapIdx = erHeap.search(id);
        int opdOffset = opdQueue.search(id);
        bool inTreatment = treatmentLog.search(id);
        if (heapIdx != -1) {
            std::snprintf(locationOut, locLen, "Hash Bucket[%d] + ER Min-Heap[idx=%d]", bucket, heapIdx);
        } else if (opdOffset != -1) {
            std::snprintf(locationOut, locLen, "Hash Bucket[%d] + OPD CircularQueue[pos=%d]", bucket, opdOffset);
        } else if (inTreatment) {
            std::snprintf(locationOut, locLen, "Hash Bucket[%d] + Treatment DoublyLinkedList", bucket);
        } else {
            std::snprintf(locationOut, locLen, "Hash Bucket[%d]", bucket);
        }
    }
    return p;
}

void HospitalSystem::loadDemoData() {
    resetAll();
    char msg[160];
    registerPatient(1001, "Arafat Rahman", 58, "01711-223344", "Acute Chest Pain", SEV_CRITICAL, nullptr, msg, sizeof(msg));
    registerPatient(1002, "Nusrat Jahan", 27, "01812-334455", "Mild Seasonal Fever", SEV_LOW, nullptr, msg, sizeof(msg));
    registerPatient(1003, "Tariqul Islam", 42, "01913-445566", "Road Accident Fracture", SEV_HIGH, nullptr, msg, sizeof(msg));
    registerPatient(1004, "Farhana Akter", 34, "01614-556677", "Routine BP Checkup", SEV_ROUTINE, nullptr, msg, sizeof(msg));
    registerPatient(1005, "Mahmudul Hasan", 66, "01515-667788", "Severe Asthma Attack", SEV_CRITICAL, nullptr, msg, sizeof(msg));
    registerPatient(1006, "Sadia Afrin", 22, "01716-778899", "High Fever & Dehydration", SEV_MODERATE, nullptr, msg, sizeof(msg));
    registerPatient(1007, "Kamrul Chowdhury", 49, "01817-889900", "Migraine Consultation", SEV_LOW, nullptr, msg, sizeof(msg));

    // Dispatch one critical patient so Treatment Doubly Linked List also starts populated
    callNextPatient("ICU Bay 1", nullptr, msg, sizeof(msg));
}

void HospitalSystem::resetAll() {
    erHeap.clear();
    opdQueue.clear();
    registry.clear();
    treatmentLog.clear();
    undoStack.clear();
    arrivalCounter = 1;
    nextActionId = 1;
    nextAutoId = 1001;
}

#ifndef PATIENT_H
#define PATIENT_H

#include <cstring>
#include <cstdio>

// Severity levels for triage (lower number = higher emergency priority)
enum Severity {
    SEV_CRITICAL = 1,   // Life-threatening (Cardiac arrest, severe trauma)
    SEV_HIGH     = 2,   // Urgent emergency (Chest pain, stroke symptoms)
    SEV_MODERATE = 3,   // Emergency needing prompt care (Fracture, high fever)
    SEV_LOW      = 4,   // Standard OPD (Mild infection, checkup)
    SEV_ROUTINE  = 5    // Routine consultation / prescription refill
};

enum PatientStatus {
    STATUS_WAITING_ER  = 0,
    STATUS_WAITING_OPD = 1,
    STATUS_IN_TREATMENT = 2,
    STATUS_DISCHARGED  = 3,
    STATUS_CANCELLED   = 4
};

struct Patient {
    int id;
    char name[64];
    int age;
    char contact[24];
    char condition[96];
    int severity;       // 1 (Critical) .. 5 (Routine)
    long long arrivalSeq; // Tie-breaker for equal severity (FIFO among same priority)
    int status;         // PatientStatus enum
    char wardOrNotes[64];

    Patient() {
        id = 0;
        name[0] = '\0';
        age = 0;
        contact[0] = '\0';
        condition[0] = '\0';
        severity = SEV_ROUTINE;
        arrivalSeq = 0;
        status = STATUS_WAITING_OPD;
        wardOrNotes[0] = '\0';
    }
};

// Safe C-string copy helper
inline void safeCopy(char* dst, const char* src, int maxLen) {
    if (!dst || maxLen <= 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    int i = 0;
    while (i < maxLen - 1 && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

inline const char* severityLabel(int sev) {
    switch (sev) {
        case SEV_CRITICAL: return "1 - CRITICAL";
        case SEV_HIGH:     return "2 - HIGH";
        case SEV_MODERATE: return "3 - MODERATE";
        case SEV_LOW:      return "4 - LOW";
        case SEV_ROUTINE:  return "5 - ROUTINE";
        default:           return "UNKNOWN";
    }
}

inline const char* statusLabel(int st) {
    switch (st) {
        case STATUS_WAITING_ER:   return "Waiting (ER Heap)";
        case STATUS_WAITING_OPD:  return "Waiting (OPD Queue)";
        case STATUS_IN_TREATMENT: return "In Treatment";
        case STATUS_DISCHARGED:   return "Discharged";
        case STATUS_CANCELLED:    return "Cancelled";
        default:                  return "Unknown";
    }
}

#endif // PATIENT_H

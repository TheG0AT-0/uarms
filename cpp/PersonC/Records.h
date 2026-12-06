// Records.h - plain data records returned by the Person C services.
#pragma once
#include <string>

/** One audit entry from grade_history: a score changing from old to new. */
struct GradeChange {
    long historyId = 0;
    bool hadOldScore = false;   ///< false for the first time the grade was entered
    double oldScore = 0;
    double newScore = 0;
    long changedByUserId = 0;
    std::string reason;
    std::string changedAt;
};

/** One fee item for one student: how much is due, paid and still owed. */
struct FeeBalance {
    long feeId = 0;
    std::string academicYear;
    double amountDue = 0;
    double amountPaid = 0;
    double balance = 0;
};

/** Identity block printed at the top of a transcript. */
struct StudentInfo {
    long studentId = 0;
    std::string studentNumber;
    std::string name;
    std::string programme;
};

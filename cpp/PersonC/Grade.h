// Grade.h - a student's grade in one course enrollment.
#pragma once
#include <iosfwd>
#include <string>
#include "../Common/IDatabase.h"

/** One row of the grades table, plus the student's name/number when listed on a mark sheet. */
class Grade {
public:
    Grade() = default;
    /** Creates a grade. Throws ValidationException if the score is outside 0-100. */
    Grade(long enrollmentId, double score, std::string letter);

    long gradeId() const;
    long enrollmentId() const;
    double score() const;
    const std::string& letter() const;
    const std::string& studentNumber() const;  ///< filled only when loaded for a mark sheet
    const std::string& studentName() const;    ///< filled only when loaded for a mark sheet
    bool isGraded() const;                     ///< false for an enrolled student with no score yet
    bool isPassing() const;                    ///< true when graded and the letter is not "F"

    /** Builds a Grade from a database row (columns may be missing; missing means "not graded yet"). */
    static Grade fromRow(const Row& row);

    /** Orders grades by score, so a mark sheet can be sorted with std::sort. */
    bool operator<(const Grade& other) const;
    /** Two grades are equal when they belong to the same enrollment and have the same score. */
    bool operator==(const Grade& other) const;
    /** Prints "S001 Ama Mensah  85.00 (A)". */
    friend std::ostream& operator<<(std::ostream& os, const Grade& g);

private:
    long gradeId_ = 0;
    long enrollmentId_ = 0;
    double score_ = 0;
    std::string letter_;
    std::string studentNumber_;
    std::string studentName_;
    bool graded_ = false;
};

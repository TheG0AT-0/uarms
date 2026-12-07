// GradeService.h - grade entry, mark sheets, grade history and grade scale CRUD.
#pragma once
#include <vector>
#include "Grade.h"
#include "GradeScale.h"
#include "../Common/IDatabase.h"
#include "Records.h"
#include "cpp\Common\UserContext.h"

/**
 * Business logic for grades. Every method checks the user's role first, then talks to the
 * database through IDatabase using prepared statements.
 *  - ADMIN: everything.
 *  - FACULTY: enter/read grades only for course offerings they teach.
 *  - STUDENT: read only their own grades.
 */
class GradeService
{
public:
    /** Uses the given connection (not owned; must outlive the service). */
    explicit GradeService(IDatabase &db);

    // ----- Grades (Create / Read / Update / Delete) -----
    /** Create or Update: saves a score for an enrollment; letter, history and audit are handled by sp_assign_grade. */
    void assignGrade(const UserContext &user, long enrollmentId, double score, const std::string &reason);
    /** Read: the grade for one enrollment. Throws NotFoundException if none or not visible to this user. */
    Grade getGrade(const UserContext &user, long enrollmentId);
    /** Read: one page (20 rows) of the mark sheet for a course offering, graded or not. Page starts at 1. */
    std::vector<Grade> markSheet(const UserContext &user, long offeringId, std::size_t page);
    /** Number of students on the mark sheet (for page counts). */
    long markSheetCount(const UserContext &user, long offeringId);
    /** Read: every score change ever made to an enrollment's grade (staff only). */
    std::vector<GradeChange> history(const UserContext &user, long enrollmentId);
    /** Delete (admin only): removes a grade and its history, reopens the enrollment, writes an audit entry. */
    void deleteGrade(const UserContext &user, long enrollmentId);

    // ----- Grade scale (CRUD; changes are admin only) -----
    /** Read: loads the whole grade scale. */
    GradeScale loadScale();
    /** Create: adds a band. Rejects overlaps with existing bands. */
    void createScaleEntry(const UserContext &user, const GradeScaleEntry &entry);
    /** Update: changes the range and points of an existing letter. Rejects overlaps. */
    void updateScaleEntry(const UserContext &user, const GradeScaleEntry &entry);
    /** Delete: removes a band. The database refuses if any grade still uses the letter. */
    void deleteScaleEntry(const UserContext &user, const std::string &letter);

private:
    void requireOfferingAccess(const UserContext &user, long offeringId);
    void ensureNoOverlap(const GradeScaleEntry &entry);
    IDatabase &db_;
};

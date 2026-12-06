#include "GradeService.h"
#include "Paging.h"
#include "RowUtil.h"
#include "../Common/UarmsException.h"

using rowutil::integer; using rowutil::num; using rowutil::str;

GradeService::GradeService(IDatabase& db) : db_(db) {}

void GradeService::requireOfferingAccess(const UserContext& user, long offeringId) {
    user.requireStaff("view or enter grades");
    auto rows = db_.query("SELECT faculty_id FROM course_offerings WHERE offering_id = ?", {std::to_string(offeringId)});
    if (rows.empty()) throw NotFoundException("Course offering not found");
    if (user.isFaculty() && integer(rows[0], "faculty_id") != user.facultyId())
        throw AuthorizationException("Faculty may only access their own course offerings");
}

void GradeService::assignGrade(const UserContext& user, long enrollmentId, double score, const std::string& reason) {
    user.requireStaff("enter grades");
    if (score < 0 || score > 100) throw ValidationException("Score must be between 0 and 100");
    // sp_assign_grade re-checks the role and teaching assignment inside the database.
    db_.execute("CALL sp_assign_grade(?, ?, ?, ?)",
                {std::to_string(enrollmentId), std::to_string(score), std::to_string(user.userId()),
                 reason.empty() ? std::string("Grade entry") : reason});
}

Grade GradeService::getGrade(const UserContext& user, long enrollmentId) {
    auto rows = db_.query(
        "SELECT g.grade_id, g.enrollment_id, g.score, g.letter_grade FROM grades g "
        "JOIN enrollments e ON e.enrollment_id = g.enrollment_id "
        "JOIN course_offerings o ON o.offering_id = e.offering_id "
        "WHERE g.enrollment_id = ? AND (? = 'ADMIN' OR (? = 'STUDENT' AND e.student_id = ?) "
        "OR (? = 'FACULTY' AND o.faculty_id = ?))",
        {std::to_string(enrollmentId), user.roleName(), user.roleName(), std::to_string(user.studentId()),
         user.roleName(), std::to_string(user.facultyId())});
    if (rows.empty()) throw NotFoundException("No grade found for this enrollment");
    return Grade::fromRow(rows[0]);
}

std::vector<Grade> GradeService::markSheet(const UserContext& user, long offeringId, std::size_t page) {
    requireOfferingAccess(user, offeringId);
    auto rows = db_.query(
        "SELECT e.enrollment_id, s.student_number, CONCAT_WS(' ', s.first_name, s.last_name) AS student_name, "
        "g.grade_id, g.score, g.letter_grade FROM enrollments e JOIN students s ON s.student_id = e.student_id "
        "LEFT JOIN grades g ON g.enrollment_id = e.enrollment_id "
        "WHERE e.offering_id = ? AND e.status <> 'DROPPED' "
        "ORDER BY s.last_name, s.first_name, e.enrollment_id" + paging::limitClause(page),
        {std::to_string(offeringId)});
    std::vector<Grade> out;
    for (const Row& r : rows) out.push_back(Grade::fromRow(r));
    return out;
}

long GradeService::markSheetCount(const UserContext& user, long offeringId) {
    requireOfferingAccess(user, offeringId);
    auto rows = db_.query("SELECT COUNT(*) AS n FROM enrollments WHERE offering_id = ? AND status <> 'DROPPED'",
                          {std::to_string(offeringId)});
    return rows.empty() ? 0 : integer(rows[0], "n");
}

std::vector<GradeChange> GradeService::history(const UserContext& user, long enrollmentId) {
    user.requireStaff("view grade history");
    auto rows = db_.query(
        "SELECT h.history_id, h.old_score, h.new_score, h.changed_by_user_id, h.reason, h.created_at "
        "FROM grade_history h JOIN grades g ON g.grade_id = h.grade_id "
        "JOIN enrollments e ON e.enrollment_id = g.enrollment_id "
        "JOIN course_offerings o ON o.offering_id = e.offering_id "
        "WHERE g.enrollment_id = ? AND (? = 'ADMIN' OR o.faculty_id = ?) ORDER BY h.history_id",
        {std::to_string(enrollmentId), user.roleName(), std::to_string(user.facultyId())});
    std::vector<GradeChange> out;
    for (const Row& r : rows) {
        GradeChange c;
        c.historyId = integer(r, "history_id");
        c.hadOldScore = !str(r, "old_score").empty();
        c.oldScore = num(r, "old_score");
        c.newScore = num(r, "new_score");
        c.changedByUserId = integer(r, "changed_by_user_id");
        c.reason = str(r, "reason");
        c.changedAt = str(r, "created_at");
        out.push_back(c);
    }
    return out;
}

void GradeService::deleteGrade(const UserContext& user, long enrollmentId) {
    user.requireAdmin("delete a grade");
    db_.execute("CALL sp_delete_grade(?, ?)", {std::to_string(enrollmentId), std::to_string(user.userId())});
}

GradeScale GradeService::loadScale() {
    GradeScale s;
    s.loadFrom(db_);
    return s;
}

void GradeService::ensureNoOverlap(const GradeScaleEntry& entry) {
    GradeScale scale = loadScale();
    for (const auto& e : scale.entries()) {
        if (e.letter() == entry.letter()) continue;
        if (entry.minScore() <= e.maxScore() && entry.maxScore() >= e.minScore())
            throw ValidationException("Score range overlaps the existing band " + e.letter());
    }
}

void GradeService::createScaleEntry(const UserContext& user, const GradeScaleEntry& entry) {
    user.requireAdmin("change the grade scale");
    ensureNoOverlap(entry);
    db_.execute("INSERT INTO grade_scale (letter_grade, min_score, max_score, grade_point) VALUES (?, ?, ?, ?)",
                {entry.letter(), std::to_string(entry.minScore()), std::to_string(entry.maxScore()),
                 std::to_string(entry.gradePoint())});
}

void GradeService::updateScaleEntry(const UserContext& user, const GradeScaleEntry& entry) {
    user.requireAdmin("change the grade scale");
    if (db_.query("SELECT 1 AS x FROM grade_scale WHERE letter_grade = ?", {entry.letter()}).empty())
        throw NotFoundException("Letter grade not found: " + entry.letter());
    ensureNoOverlap(entry);
    db_.execute("UPDATE grade_scale SET min_score = ?, max_score = ?, grade_point = ? WHERE letter_grade = ?",
                {std::to_string(entry.minScore()), std::to_string(entry.maxScore()),
                 std::to_string(entry.gradePoint()), entry.letter()});
}

void GradeService::deleteScaleEntry(const UserContext& user, const std::string& letter) {
    user.requireAdmin("change the grade scale");
    if (db_.execute("DELETE FROM grade_scale WHERE letter_grade = ?", {letter}) == 0)
        throw NotFoundException("Letter grade not found: " + letter);
}

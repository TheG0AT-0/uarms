#include "StudentLookup.h"
#include "RowUtil.h"
#include "../Common/UarmsException.h"

StudentInfo StudentLookup::find(IDatabase& db, long studentId) {
    auto rows = db.query(
        "SELECT s.student_id, s.student_number, CONCAT_WS(' ', s.first_name, s.middle_name, s.last_name) AS name, "
        "COALESCE(p.name, '') AS programme FROM students s LEFT JOIN programmes p ON p.programme_id = s.programme_id "
        "WHERE s.student_id = ?", {std::to_string(studentId)});
    if (rows.empty()) throw NotFoundException("Student not found");
    StudentInfo info;
    info.studentId = rowutil::integer(rows[0], "student_id");
    info.studentNumber = rowutil::str(rows[0], "student_number");
    info.name = rowutil::str(rows[0], "name");
    info.programme = rowutil::str(rows[0], "programme");
    return info;
}

void StudentLookup::requireOwnerOrStaff(const UserContext& user, long studentId, const std::string& what) {
    if (user.isStudent() && user.studentId() != studentId)
        throw AuthorizationException("Students may only view their own " + what);
}

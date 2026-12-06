#include "TranscriptService.h"
#include "StudentLookup.h"
#include "../Common/UarmsException.h"

TranscriptService::TranscriptService(IDatabase& db) : db_(db) {}

Transcript TranscriptService::build(const UserContext& user, long studentId) {
    if (user.isFaculty()) throw AuthorizationException("Faculty may not generate transcripts");
    StudentLookup::requireOwnerOrStaff(user, studentId, "transcript");
    Transcript t(StudentLookup::find(db_, studentId));
    for (const Row& r : db_.query(
             "SELECT semester, course_code, title, credits, score, letter_grade, grade_point FROM v_transcript "
             "WHERE student_id = ? ORDER BY start_date, course_code", {std::to_string(studentId)}))
        t.addLine(TranscriptLine::fromRow(r));
    return t;
}

TranscriptReport TranscriptService::report(const UserContext& user, long studentId) {
    return TranscriptReport(build(user, studentId));
}

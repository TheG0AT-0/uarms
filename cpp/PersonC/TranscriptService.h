// TranscriptService.h - builds a student's transcript from the database.
#pragma once
#include "../Common/IDatabase.h"
#include "Transcript.h"
#include "TranscriptReport.h"
#include "cpp\Common\UserContext.h"

/** Loads transcripts. ADMIN may build any student's; a STUDENT only their own; FACULTY none. */
class TranscriptService
{
public:
    /** Uses the given connection (not owned; must outlive the service). */
    explicit TranscriptService(IDatabase &db);
    /** Loads the student and all graded courses (oldest semester first) into a Transcript. */
    Transcript build(const UserContext &user, long studentId);
    /** Builds the transcript and wraps it in a printable report. */
    TranscriptReport report(const UserContext &user, long studentId);

private:
    IDatabase &db_;
};

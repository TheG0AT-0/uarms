// TranscriptReport.h - official transcript for one student.
#pragma once
#include "Report.h"
#include "Transcript.h"

/** Prints a student's courses grouped by semester with semester GPA and cumulative GPA. */
class TranscriptReport : public Report {
public:
    /** Wraps the transcript to print. */
    explicit TranscriptReport(Transcript transcript);

protected:
    std::string title() const override;
    std::string body() const override;

private:
    Transcript transcript_;
};

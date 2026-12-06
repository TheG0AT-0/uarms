#include "TranscriptReport.h"
#include <sstream>

TranscriptReport::TranscriptReport(Transcript transcript) : transcript_(std::move(transcript)) {}

std::string TranscriptReport::title() const { return "OFFICIAL TRANSCRIPT"; }

std::string TranscriptReport::body() const {
    const StudentInfo& s = transcript_.student();
    std::ostringstream os;
    os << "Student:   " << s.name << "\nNumber:    " << s.studentNumber << "\nProgramme: " << s.programme << "\n\n";
    for (const auto& sem : transcript_.semesters()) {
        os << sem << "\n" << pad("Code", 10) << pad("Course", 34) << pad("Credits", 9) << pad("Score", 8) << "Grade\n";
        for (const auto& l : transcript_.linesIn(sem))
            os << pad(l.courseCode(), 10) << pad(l.title(), 34) << pad(fmt(l.credits()), 9)
               << pad(fmt(l.score()), 8) << l.letter() << "\n";
        os << "  Semester GPA: " << fmt(transcript_.semesterGpa(sem)) << "\n\n";
    }
    os << "Credits attempted: " << fmt(transcript_.creditsAttempted())
       << "   Credits earned: " << fmt(transcript_.creditsEarned()) << "\n"
       << "CUMULATIVE GPA: " << fmt(transcript_.cumulativeGpa()) << "\n";
    return os.str();
}

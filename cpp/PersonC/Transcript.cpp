#include "Transcript.h"
#include <algorithm>

Transcript::Transcript(StudentInfo student) : student_(std::move(student)) {}

void Transcript::addLine(const TranscriptLine& line) { lines_.push_back(line); }
const StudentInfo& Transcript::student() const { return student_; }
const std::vector<TranscriptLine>& Transcript::lines() const { return lines_; }

std::vector<std::string> Transcript::semesters() const {
    std::vector<std::string> out;
    for (const auto& l : lines_)
        if (std::find(out.begin(), out.end(), l.semester()) == out.end()) out.push_back(l.semester());
    return out;
}

std::vector<TranscriptLine> Transcript::linesIn(const std::string& semester) const {
    std::vector<TranscriptLine> out;
    for (const auto& l : lines_) if (l.semester() == semester) out.push_back(l);
    return out;
}

double Transcript::creditsAttempted() const {
    double t = 0;
    for (const auto& l : lines_) t += l.credits();
    return t;
}

double Transcript::creditsEarned() const {
    double t = 0;
    for (const auto& l : lines_) if (l.gradePoint() > 0) t += l.credits();
    return t;
}

double Transcript::gpaOf(const std::vector<TranscriptLine>& lines) {
    double credits = 0, points = 0;
    for (const auto& l : lines) { credits += l.credits(); points += l.qualityPoints(); }
    return credits > 0 ? points / credits : 0.0;
}

double Transcript::semesterGpa(const std::string& semester) const { return gpaOf(linesIn(semester)); }
double Transcript::cumulativeGpa() const { return gpaOf(lines_); }

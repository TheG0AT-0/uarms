// Transcript.h - a student's full academic record with GPA calculations.
#pragma once
#include <string>
#include <vector>
#include "Records.h"
#include "TranscriptLine.h"

/** A student plus all their graded courses. Computes semester and cumulative GPA itself. */
class Transcript {
public:
    /** Starts an empty transcript for a student. */
    explicit Transcript(StudentInfo student);

    /** Adds a course line (lines are kept in the order added, which is chronological). */
    void addLine(const TranscriptLine& line);
    const StudentInfo& student() const;
    const std::vector<TranscriptLine>& lines() const;
    /** Semester names in the order they first appear. */
    std::vector<std::string> semesters() const;
    /** Lines belonging to one semester. */
    std::vector<TranscriptLine> linesIn(const std::string& semester) const;
    /** Total credits of all graded courses. */
    double creditsAttempted() const;
    /** Credits of courses with grade point above 0. */
    double creditsEarned() const;
    /** GPA of one semester = sum(credits x points) / sum(credits); 0 when there are no lines. */
    double semesterGpa(const std::string& semester) const;
    /** Cumulative GPA over every line; 0 when there are no lines. */
    double cumulativeGpa() const;

private:
    static double gpaOf(const std::vector<TranscriptLine>& lines);
    StudentInfo student_;
    std::vector<TranscriptLine> lines_;
};

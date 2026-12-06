// TranscriptLine.h - one graded course on a transcript.
#pragma once
#include <string>
#include "../Common/IDatabase.h"

/** One row of v_transcript: a course a student took, with its credits, score, letter and grade points. */
class TranscriptLine {
public:
    TranscriptLine() = default;
    const std::string& semester() const;
    const std::string& courseCode() const;
    const std::string& title() const;
    double credits() const;
    double score() const;
    const std::string& letter() const;
    double gradePoint() const;
    /** credits x grade point: the numerator of the GPA formula. */
    double qualityPoints() const;
    /** Builds a line from a v_transcript row. */
    static TranscriptLine fromRow(const Row& row);

private:
    std::string semester_, code_, title_, letter_;
    double credits_ = 0, score_ = 0, point_ = 0;
};

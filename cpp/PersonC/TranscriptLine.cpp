#include "TranscriptLine.h"
#include "RowUtil.h"

const std::string& TranscriptLine::semester() const { return semester_; }
const std::string& TranscriptLine::courseCode() const { return code_; }
const std::string& TranscriptLine::title() const { return title_; }
double TranscriptLine::credits() const { return credits_; }
double TranscriptLine::score() const { return score_; }
const std::string& TranscriptLine::letter() const { return letter_; }
double TranscriptLine::gradePoint() const { return point_; }
double TranscriptLine::qualityPoints() const { return credits_ * point_; }

TranscriptLine TranscriptLine::fromRow(const Row& row) {
    TranscriptLine l;
    l.semester_ = rowutil::str(row, "semester");
    l.code_ = rowutil::str(row, "course_code");
    l.title_ = rowutil::str(row, "title");
    l.letter_ = rowutil::str(row, "letter_grade");
    l.credits_ = rowutil::num(row, "credits");
    l.score_ = rowutil::num(row, "score");
    l.point_ = rowutil::num(row, "grade_point");
    return l;
}

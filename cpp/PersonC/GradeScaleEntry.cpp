#include "GradeScaleEntry.h"
#include "RowUtil.h"
#include "../Common/UarmsException.h"

GradeScaleEntry::GradeScaleEntry(std::string letter, double minScore, double maxScore, double gradePoint)
    : letter_(std::move(letter)), min_(minScore), max_(maxScore), point_(gradePoint) {
    if (letter_.empty() || letter_.size() > 2) throw ValidationException("Letter grade must be 1-2 characters");
    if (min_ > max_) throw ValidationException("Minimum score cannot exceed maximum score");
    if (min_ < 0 || max_ > 100) throw ValidationException("Scores must be between 0 and 100");
    if (point_ < 0 || point_ > 4.5) throw ValidationException("Grade point must be between 0 and 4.5");
}

const std::string& GradeScaleEntry::letter() const { return letter_; }
double GradeScaleEntry::minScore() const { return min_; }
double GradeScaleEntry::maxScore() const { return max_; }
double GradeScaleEntry::gradePoint() const { return point_; }
bool GradeScaleEntry::contains(double score) const { return score >= min_ && score <= max_; }

GradeScaleEntry GradeScaleEntry::fromRow(const Row& row) {
    return GradeScaleEntry(rowutil::str(row, "letter_grade"), rowutil::num(row, "min_score"),
                           rowutil::num(row, "max_score"), rowutil::num(row, "grade_point"));
}

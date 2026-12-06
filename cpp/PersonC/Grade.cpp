#include "Grade.h"
#include <iomanip>
#include <ostream>
#include "RowUtil.h"
#include "../Common/UarmsException.h"

Grade::Grade(long enrollmentId, double score, std::string letter)
    : enrollmentId_(enrollmentId), score_(score), letter_(std::move(letter)), graded_(true) {
    if (score < 0 || score > 100) throw ValidationException("Score must be between 0 and 100");
}

long Grade::gradeId() const { return gradeId_; }
long Grade::enrollmentId() const { return enrollmentId_; }
double Grade::score() const { return score_; }
const std::string& Grade::letter() const { return letter_; }
const std::string& Grade::studentNumber() const { return studentNumber_; }
const std::string& Grade::studentName() const { return studentName_; }
bool Grade::isGraded() const { return graded_; }
bool Grade::isPassing() const { return graded_ && letter_ != "F"; }

Grade Grade::fromRow(const Row& row) {
    Grade g;
    g.gradeId_ = rowutil::integer(row, "grade_id");
    g.enrollmentId_ = rowutil::integer(row, "enrollment_id");
    g.letter_ = rowutil::str(row, "letter_grade");
    g.graded_ = !g.letter_.empty();
    g.score_ = g.graded_ ? rowutil::num(row, "score") : 0.0;
    g.studentNumber_ = rowutil::str(row, "student_number");
    g.studentName_ = rowutil::str(row, "student_name");
    return g;
}

bool Grade::operator<(const Grade& other) const { return score_ < other.score_; }
bool Grade::operator==(const Grade& other) const {
    return enrollmentId_ == other.enrollmentId_ && score_ == other.score_;
}

std::ostream& operator<<(std::ostream& os, const Grade& g) {
    os << g.studentNumber_ << ' ' << g.studentName_ << "  ";
    if (g.graded_) os << std::fixed << std::setprecision(2) << g.score_ << " (" << g.letter_ << ")";
    else os << "not graded";
    return os;
}

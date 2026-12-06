#include "GradeScale.h"
#include <algorithm>
#include "../Common/UarmsException.h"

void GradeScale::loadFrom(IDatabase& db) {
    entries_.clear();
    for (const Row& r : db.query("SELECT letter_grade, min_score, max_score, grade_point FROM grade_scale ORDER BY min_score DESC"))
        entries_.push_back(GradeScaleEntry::fromRow(r));
}

std::string GradeScale::letterFor(double score) const {
    if (score < 0 || score > 100) throw ValidationException("Score must be between 0 and 100");
    for (const auto& e : entries_) if (e.contains(score)) return e.letter();
    throw ValidationException("No grade band covers this score");
}

double GradeScale::pointFor(const std::string& letter) const {
    auto it = std::find_if(entries_.begin(), entries_.end(),
                           [&](const GradeScaleEntry& e) { return e.letter() == letter; });
    if (it == entries_.end()) throw NotFoundException("Unknown letter grade: " + letter);
    return it->gradePoint();
}

const std::vector<GradeScaleEntry>& GradeScale::entries() const { return entries_; }
bool GradeScale::empty() const { return entries_.empty(); }

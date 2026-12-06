// GradeScaleEntry.h - one row of the grade_scale table.
#pragma once
#include <string>
#include "../Common/IDatabase.h"

/** One band of the grading scale, e.g. "B+" covers scores 75.00-79.99 and is worth 3.5 points. */
class GradeScaleEntry {
public:
    GradeScaleEntry() = default;
    /** Creates an entry. Throws ValidationException if min > max or the points are outside 0-4.5. */
    GradeScaleEntry(std::string letter, double minScore, double maxScore, double gradePoint);

    const std::string& letter() const;  ///< letter grade, e.g. "A"
    double minScore() const;            ///< lowest score in the band
    double maxScore() const;            ///< highest score in the band
    double gradePoint() const;          ///< points used in the GPA
    /** True when score falls inside [minScore, maxScore]. */
    bool contains(double score) const;
    /** Builds an entry from a grade_scale row. */
    static GradeScaleEntry fromRow(const Row& row);

private:
    std::string letter_;
    double min_ = 0, max_ = 0, point_ = 0;
};

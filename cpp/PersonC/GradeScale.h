// GradeScale.h - the whole grading scale, used to turn scores into letters and points.
#pragma once
#include <vector>
#include "GradeScaleEntry.h"
#include "../Common/IDatabase.h"

/** Collection of GradeScaleEntry objects loaded from the grade_scale table. */
class GradeScale {
public:
    /** Replaces the contents with the rows currently stored in the database (highest grade first). */
    void loadFrom(IDatabase& db);
    /** Letter for a score. Throws ValidationException if the score is outside 0-100 or no band covers it. */
    std::string letterFor(double score) const;
    /** Grade points for a letter. Throws NotFoundException for an unknown letter. */
    double pointFor(const std::string& letter) const;
    /** All entries, highest first. */
    const std::vector<GradeScaleEntry>& entries() const;
    /** True when no entries are loaded. */
    bool empty() const;

private:
    std::vector<GradeScaleEntry> entries_;
};

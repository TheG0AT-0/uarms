// GraduationClass.h - a degree classification band such as "First Class".
#pragma once
#include <string>
#include "../Common/IDatabase.h"

/** One row of graduation_classes: a name with the GPA range that earns it. */
class GraduationClass {
public:
    GraduationClass() = default;
    /** Creates a class. Throws ValidationException if min > max or the GPAs are outside 0-4.5. */
    GraduationClass(std::string name, double minGpa, double maxGpa);

    long classId() const;
    const std::string& name() const;
    double minGpa() const;
    double maxGpa() const;
    /** True when the GPA (rounded to 2 decimals) lies in [minGpa, maxGpa]. */
    bool contains(double gpa) const;
    /** Builds a GraduationClass from a database row. */
    static GraduationClass fromRow(const Row& row);

private:
    long classId_ = 0;
    std::string name_;
    double min_ = 0, max_ = 0;
};

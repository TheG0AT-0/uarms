#include "GraduationClass.h"
#include <cmath>
#include "RowUtil.h"
#include "../Common/UarmsException.h"

GraduationClass::GraduationClass(std::string name, double minGpa, double maxGpa)
    : name_(std::move(name)), min_(minGpa), max_(maxGpa) {
    if (name_.empty()) throw ValidationException("Class name is required");
    if (min_ > max_) throw ValidationException("Minimum GPA cannot exceed maximum GPA");
    if (min_ < 0 || max_ > 4.5) throw ValidationException("GPA must be between 0 and 4.5");
}

long GraduationClass::classId() const { return classId_; }
const std::string& GraduationClass::name() const { return name_; }
double GraduationClass::minGpa() const { return min_; }
double GraduationClass::maxGpa() const { return max_; }
bool GraduationClass::contains(double gpa) const {
    double g = std::round(gpa * 100.0) / 100.0;
    return g >= min_ && g <= max_;
}

GraduationClass GraduationClass::fromRow(const Row& row) {
    GraduationClass c(rowutil::str(row, "name"), rowutil::num(row, "min_gpa"), rowutil::num(row, "max_gpa"));
    c.classId_ = rowutil::integer(row, "class_id");
    return c;
}

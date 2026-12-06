#include "GraduateRecord.h"
#include "RowUtil.h"

const std::string& GraduateRecord::studentNumber() const { return number_; }
const std::string& GraduateRecord::name() const { return name_; }
const std::string& GraduateRecord::programme() const { return programme_; }
double GraduateRecord::creditsEarned() const { return credits_; }
double GraduateRecord::cgpa() const { return cgpa_; }
const std::string& GraduateRecord::graduatingClass() const { return class_; }

GraduateRecord GraduateRecord::fromRow(const Row& row) {
    GraduateRecord g;
    g.number_ = rowutil::str(row, "student_number");
    g.name_ = rowutil::str(row, "student_name");
    g.programme_ = rowutil::str(row, "programme");
    g.class_ = rowutil::str(row, "graduating_class");
    g.credits_ = rowutil::num(row, "credits_earned");
    g.cgpa_ = rowutil::num(row, "cgpa");
    return g;
}

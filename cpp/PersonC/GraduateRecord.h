// GraduateRecord.h - one line of the graduating list.
#pragma once
#include <string>
#include "../Common/IDatabase.h"

/** A qualified student with their GPA and graduating class (row of v_graduation_list). */
class GraduateRecord {
public:
    GraduateRecord() = default;
    const std::string& studentNumber() const;
    const std::string& name() const;
    const std::string& programme() const;
    double creditsEarned() const;
    double cgpa() const;
    const std::string& graduatingClass() const;
    /** Builds a record from a v_graduation_list row. */
    static GraduateRecord fromRow(const Row& row);

private:
    std::string number_, name_, programme_, class_;
    double credits_ = 0, cgpa_ = 0;
};

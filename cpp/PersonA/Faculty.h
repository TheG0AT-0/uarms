#ifndef UARMS_PEOPLE_FACULTY_H
#define UARMS_PEOPLE_FACULTY_H

#include "Person.h"

namespace uarms {
namespace people {

/**
 * @class Faculty
 * @brief A lecturer captured from the Academic Staff application form.
 *
 * Adds department, academic rank, qualification and hire date to Person.
 */
class Faculty : public Person {
public:
    /** @brief Creates an empty faculty member. */
    Faculty();

    /** @return "FACULTY". */
    std::string getRole() const override;

    /** @brief Prints the faculty member's profile. @param out stream to print to */
    void displayProfile(std::ostream& out) const override;

    int getDepartmentId() const { return m_departmentId; }                          ///< department_id (0 = none)
    const std::string& getAcademicRank() const { return m_academicRank; }           ///< e.g. Lecturer
    const std::string& getHighestQualification() const { return m_highestQualification; } ///< e.g. PhD
    const std::string& getHireDate() const { return m_hireDate; }                   ///< YYYY-MM-DD

    void setDepartmentId(int value) { m_departmentId = value; }                     ///< set department_id
    void setAcademicRank(const std::string& value) { m_academicRank = value; }      ///< set rank
    void setHighestQualification(const std::string& value) { m_highestQualification = value; } ///< set qualification
    void setHireDate(const std::string& value) { m_hireDate = value; }              ///< set hire date

private:
    int m_departmentId;                   ///< department_id, 0 when not chosen
    std::string m_academicRank;           ///< academic rank
    std::string m_highestQualification;   ///< highest qualification
    std::string m_hireDate;               ///< hire date
};

} // namespace people
} // namespace uarms

#endif // UARMS_PEOPLE_FACULTY_H

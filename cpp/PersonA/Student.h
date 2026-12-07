#ifndef UARMS_PEOPLE_STUDENT_H
#define UARMS_PEOPLE_STUDENT_H

#include "Person.h"

namespace uarms {
namespace people {

/**
 * @class Student
 * @brief A student captured from the Admission Application form.
 *
 * Adds programme, admission date, previous school and academic status to Person.
 */
class Student : public Person {
public:
    /** @brief Creates an empty student with status ACTIVE. */
    Student();

    /** @return "STUDENT". */
    std::string getRole() const override;

    /** @brief Prints the student's profile. @param out stream to print to */
    void displayProfile(std::ostream& out) const override;

    /**
     * @brief Checks a status word.
     * @param value text to test
     * @return true for ACTIVE, DEFERRED, WITHDRAWN or GRADUATED
     */
    static bool isValidStatus(const std::string& value);

    int getProgrammeId() const { return m_programmeId; }                   ///< programme_id (0 = none)
    const std::string& getAdmissionDate() const { return m_admissionDate; } ///< YYYY-MM-DD
    const std::string& getPreviousSchool() const { return m_previousSchool; } ///< previous school
    const std::string& getStatus() const { return m_status; }              ///< ACTIVE/DEFERRED/WITHDRAWN/GRADUATED

    void setProgrammeId(int value) { m_programmeId = value; }              ///< set programme_id
    void setAdmissionDate(const std::string& value) { m_admissionDate = value; } ///< set admission date
    void setPreviousSchool(const std::string& value) { m_previousSchool = value; } ///< set previous school
    /** @brief Sets the status. @throws std::invalid_argument if not a valid status. */
    void setStatus(const std::string& value);

private:
    int m_programmeId;              ///< programme_id, 0 when not chosen
    std::string m_admissionDate;    ///< admission date
    std::string m_previousSchool;   ///< previous school attended
    std::string m_status;           ///< academic status
};

} // namespace people
} // namespace uarms

#endif // UARMS_PEOPLE_STUDENT_H

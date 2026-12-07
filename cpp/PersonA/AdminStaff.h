#ifndef UARMS_PEOPLE_ADMINSTAFF_H
#define UARMS_PEOPLE_ADMINSTAFF_H

#include "Person.h"

namespace uarms {
namespace people {

/**
 * @class AdminStaff
 * @brief A registry / administration employee. Adds job title, office and hire date to Person.
 */
class AdminStaff : public Person {
public:
    /** @brief Creates an empty admin staff member. */
    AdminStaff();

    /** @return "ADMIN". */
    std::string getRole() const override;

    /** @brief Prints the profile. @param out stream to print to */
    void displayProfile(std::ostream& out) const override;

    const std::string& getJobTitle() const { return m_jobTitle; } ///< job title
    const std::string& getOffice() const { return m_office; }     ///< office / location
    const std::string& getHireDate() const { return m_hireDate; } ///< YYYY-MM-DD

    void setJobTitle(const std::string& value) { m_jobTitle = value; } ///< set job title
    void setOffice(const std::string& value) { m_office = value; }     ///< set office
    void setHireDate(const std::string& value) { m_hireDate = value; } ///< set hire date

private:
    std::string m_jobTitle; ///< job title
    std::string m_office;   ///< office
    std::string m_hireDate; ///< hire date
};

} // namespace people
} // namespace uarms

#endif // UARMS_PEOPLE_ADMINSTAFF_H

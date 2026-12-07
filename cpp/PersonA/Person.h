#ifndef UARMS_PEOPLE_PERSON_H
#define UARMS_PEOPLE_PERSON_H

#include <iosfwd>
#include <string>

namespace uarms {
namespace people {

/**
 * @class Person
 * @brief Abstract base class for everyone the system stores (Student, Faculty, AdminStaff).
 *
 * Holds the attributes common to the Admission Application form and the
 * Academic Staff application form. Subclasses add their own fields and
 * override getRole() and displayProfile() (polymorphism). Dates are kept as
 * "YYYY-MM-DD" text, matching MySQL DATE.
 */
class Person {
public:
    /** @brief Creates an empty person (id 0 means "not saved yet"). */
    Person();

    virtual ~Person() = default;

    /** @return the role name used in the users table: "STUDENT", "FACULTY" or "ADMIN". */
    virtual std::string getRole() const = 0;

    /**
     * @brief Prints the full profile for the console.
     * @param out stream to print to
     */
    virtual void displayProfile(std::ostream& out) const = 0;

    /** @return first + middle + last name as one line. */
    std::string getFullName() const;

    // ---- Accessors (read) ----
    int getId() const { return m_id; }                                       ///< database primary key
    const std::string& getIdentifier() const { return m_identifier; }        ///< student_number or staff_number
    const std::string& getFirstName() const { return m_firstName; }          ///< first name
    const std::string& getMiddleName() const { return m_middleName; }        ///< middle name (may be empty)
    const std::string& getLastName() const { return m_lastName; }            ///< last name
    const std::string& getDateOfBirth() const { return m_dateOfBirth; }      ///< YYYY-MM-DD or empty
    const std::string& getGender() const { return m_gender; }                ///< gender text
    const std::string& getEmail() const { return m_email; }                  ///< unique email address
    const std::string& getPhone() const { return m_phone; }                  ///< phone number
    const std::string& getAddress() const { return m_address; }              ///< postal / home address
    const std::string& getNationality() const { return m_nationality; }      ///< nationality
    const std::string& getEmergencyContactName() const { return m_emergencyContactName; }   ///< emergency contact
    const std::string& getEmergencyContactPhone() const { return m_emergencyContactPhone; } ///< emergency phone
    bool isActive() const { return m_isActive; }                             ///< false once soft-deleted

    // ---- Mutators (write); the name and email setters validate ----
    void setId(int id) { m_id = id; }                                        ///< set the primary key
    void setIdentifier(const std::string& value) { m_identifier = value; }   ///< set student/staff number
    /** @brief Sets the first name. @throws std::invalid_argument if blank. */
    void setFirstName(const std::string& value);
    void setMiddleName(const std::string& value) { m_middleName = value; }   ///< set middle name
    /** @brief Sets the last name. @throws std::invalid_argument if blank. */
    void setLastName(const std::string& value);
    void setDateOfBirth(const std::string& value) { m_dateOfBirth = value; } ///< set YYYY-MM-DD
    void setGender(const std::string& value) { m_gender = value; }           ///< set gender
    /** @brief Sets the email. @throws std::invalid_argument if it has no '@' and '.'. */
    void setEmail(const std::string& value);
    void setPhone(const std::string& value) { m_phone = value; }             ///< set phone
    void setAddress(const std::string& value) { m_address = value; }         ///< set address
    void setNationality(const std::string& value) { m_nationality = value; } ///< set nationality
    void setEmergencyContactName(const std::string& value) { m_emergencyContactName = value; }   ///< set emergency name
    void setEmergencyContactPhone(const std::string& value) { m_emergencyContactPhone = value; } ///< set emergency phone
    void setActive(bool value) { m_isActive = value; }                       ///< set active flag

protected:
    /**
     * @brief Prints the shared fields; subclasses call this first in displayProfile().
     * @param out stream to print to
     */
    void displayCommonFields(std::ostream& out) const;

private:
    int m_id;                            ///< primary key (0 = not saved)
    std::string m_identifier;            ///< student_number or staff_number
    std::string m_firstName;             ///< first name
    std::string m_middleName;            ///< middle name
    std::string m_lastName;              ///< last name
    std::string m_dateOfBirth;           ///< YYYY-MM-DD
    std::string m_gender;                ///< gender
    std::string m_email;                 ///< email
    std::string m_phone;                 ///< phone
    std::string m_address;               ///< address
    std::string m_nationality;           ///< nationality
    std::string m_emergencyContactName;  ///< emergency contact name
    std::string m_emergencyContactPhone; ///< emergency contact phone
    bool m_isActive;                     ///< soft-delete flag
};

} // namespace people
} // namespace uarms

#endif // UARMS_PEOPLE_PERSON_H

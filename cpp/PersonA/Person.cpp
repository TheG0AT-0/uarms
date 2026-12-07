#include "Person.h"

#include <ostream>
#include <stdexcept>

namespace uarms {
namespace people {

namespace {

/** @return value, or "-" when it is empty (for tidy profile output). */
std::string orDash(const std::string& value) { return value.empty() ? "-" : value; }

} // namespace

Person::Person() : m_id(0), m_isActive(true) {}

std::string Person::getFullName() const {
    std::string name = m_firstName;
    if (!m_middleName.empty()) {
        name += " " + m_middleName;
    }
    return name + " " + m_lastName;
}

void Person::setFirstName(const std::string& value) {
    if (value.empty()) {
        throw std::invalid_argument("First name cannot be empty.");
    }
    m_firstName = value;
}

void Person::setLastName(const std::string& value) {
    if (value.empty()) {
        throw std::invalid_argument("Last name cannot be empty.");
    }
    m_lastName = value;
}

void Person::setEmail(const std::string& value) {
    if (value.find('@') == std::string::npos || value.find('.') == std::string::npos) {
        throw std::invalid_argument("Email must look like name@example.com.");
    }
    m_email = value;
}

void Person::displayCommonFields(std::ostream& out) const {
    out << "  ID:                 " << m_id << "\n"
        << "  Number:             " << m_identifier << "\n"
        << "  Name:               " << getFullName() << "\n"
        << "  Date of birth:      " << orDash(m_dateOfBirth) << "\n"
        << "  Gender:             " << orDash(m_gender) << "\n"
        << "  Nationality:        " << orDash(m_nationality) << "\n"
        << "  Email:              " << m_email << "\n"
        << "  Phone:              " << orDash(m_phone) << "\n"
        << "  Address:            " << orDash(m_address) << "\n"
        << "  Emergency contact:  " << orDash(m_emergencyContactName) << " (" << orDash(m_emergencyContactPhone) << ")\n";
}

} // namespace people
} // namespace uarms

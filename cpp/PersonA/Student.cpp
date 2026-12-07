#include "Student.h"

#include <ostream>
#include <stdexcept>

namespace uarms {
namespace people {

Student::Student() : m_programmeId(0), m_status("ACTIVE") {}

std::string Student::getRole() const { return "STUDENT"; }

bool Student::isValidStatus(const std::string& value) {
    return value == "ACTIVE" || value == "DEFERRED" || value == "WITHDRAWN" || value == "GRADUATED";
}

void Student::setStatus(const std::string& value) {
    if (!isValidStatus(value)) {
        throw std::invalid_argument("Status must be ACTIVE, DEFERRED, WITHDRAWN or GRADUATED.");
    }
    m_status = value;
}

void Student::displayProfile(std::ostream& out) const {
    out << "--- Student ---\n";
    displayCommonFields(out);
    out << "  Programme ID:       " << (m_programmeId == 0 ? std::string("-") : std::to_string(m_programmeId)) << "\n"
        << "  Admission date:     " << (m_admissionDate.empty() ? "-" : m_admissionDate) << "\n"
        << "  Previous school:    " << (m_previousSchool.empty() ? "-" : m_previousSchool) << "\n"
        << "  Status:             " << m_status << (isActive() ? "" : "  (record removed)") << "\n";
}

} // namespace people
} // namespace uarms

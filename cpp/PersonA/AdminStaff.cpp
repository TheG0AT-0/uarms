#include "AdminStaff.h"

#include <ostream>

namespace uarms {
namespace people {

AdminStaff::AdminStaff() {}

std::string AdminStaff::getRole() const { return "ADMIN"; }

void AdminStaff::displayProfile(std::ostream& out) const {
    out << "--- Admin staff ---\n";
    displayCommonFields(out);
    out << "  Job title:          " << (m_jobTitle.empty() ? "-" : m_jobTitle) << "\n"
        << "  Office:             " << (m_office.empty() ? "-" : m_office) << "\n"
        << "  Hire date:          " << (m_hireDate.empty() ? "-" : m_hireDate) << "\n"
        << (isActive() ? "" : "  (record removed)\n");
}

} // namespace people
} // namespace uarms

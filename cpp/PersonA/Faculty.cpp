#include "Faculty.h"

#include <ostream>

namespace uarms {
namespace people {

Faculty::Faculty() : m_departmentId(0) {}

std::string Faculty::getRole() const { return "FACULTY"; }

void Faculty::displayProfile(std::ostream& out) const {
    out << "--- Faculty ---\n";
    displayCommonFields(out);
    out << "  Department ID:      " << (m_departmentId == 0 ? std::string("-") : std::to_string(m_departmentId)) << "\n"
        << "  Academic rank:      " << (m_academicRank.empty() ? "-" : m_academicRank) << "\n"
        << "  Qualification:      " << (m_highestQualification.empty() ? "-" : m_highestQualification) << "\n"
        << "  Hire date:          " << (m_hireDate.empty() ? "-" : m_hireDate) << "\n"
        << (isActive() ? "" : "  (record removed)\n");
}

} // namespace people
} // namespace uarms

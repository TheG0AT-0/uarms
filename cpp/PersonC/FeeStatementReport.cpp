#include "FeeStatementReport.h"
#include <sstream>

FeeStatementReport::FeeStatementReport(StudentInfo student, std::vector<FeeBalance> balances)
    : student_(std::move(student)), balances_(std::move(balances)) {}

std::string FeeStatementReport::title() const { return "FEE STATEMENT"; }

std::string FeeStatementReport::body() const {
    std::ostringstream os;
    double due = 0, paid = 0;
    os << "Student: " << student_.name << " (" << student_.studentNumber << ")\n\n"
       << pad("Year", 12) << pad("Due", 14) << pad("Paid", 14) << "Balance\n";
    for (const auto& b : balances_) {
        os << pad(b.academicYear, 12) << pad(fmt(b.amountDue), 14) << pad(fmt(b.amountPaid), 14) << fmt(b.balance) << "\n";
        due += b.amountDue; paid += b.amountPaid;
    }
    os << "\nTOTAL DUE " << fmt(due) << "  PAID " << fmt(paid) << "  OUTSTANDING " << fmt(due - paid) << "\n";
    return os.str();
}

// FeeStatementReport.h - what a student has been charged, has paid and still owes.
#pragma once
#include <vector>
#include "Records.h"
#include "Report.h"

/** Prints one line per fee item and the total outstanding balance. */
class FeeStatementReport : public Report {
public:
    /** Takes the student and their fee balances. */
    FeeStatementReport(StudentInfo student, std::vector<FeeBalance> balances);

protected:
    std::string title() const override;
    std::string body() const override;

private:
    StudentInfo student_;
    std::vector<FeeBalance> balances_;
};

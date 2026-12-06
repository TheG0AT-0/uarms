// GraduatingListReport.h - list of qualified students with GPA and class.
#pragma once
#include <vector>
#include "GraduateRecord.h"
#include "Report.h"

/** Prints the graduating list, best GPA first, with a count per graduating class. */
class GraduatingListReport : public Report {
public:
    /** Takes the graduates to print (already ordered by the caller). */
    explicit GraduatingListReport(std::vector<GraduateRecord> graduates);

protected:
    std::string title() const override;
    std::string body() const override;

private:
    std::vector<GraduateRecord> graduates_;
};

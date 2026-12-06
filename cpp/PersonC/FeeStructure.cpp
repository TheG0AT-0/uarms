#include "FeeStructure.h"
#include <cctype>
#include "RowUtil.h"
#include "../Common/UarmsException.h"

FeeStructure::FeeStructure(long programmeId, std::string academicYear, double amount)
    : programmeId_(programmeId), year_(std::move(academicYear)), amount_(amount) {
    bool ok = year_.size() == 9 && year_[4] == '/';
    for (size_t i = 0; ok && i < 9; ++i) if (i != 4 && !std::isdigit(static_cast<unsigned char>(year_[i]))) ok = false;
    if (!ok) throw ValidationException("Academic year must look like 2026/2027");
    if (amount_ <= 0) throw ValidationException("Fee amount must be above 0");
    if (programmeId_ <= 0) throw ValidationException("A programme must be chosen");
}

long FeeStructure::feeId() const { return feeId_; }
long FeeStructure::programmeId() const { return programmeId_; }
const std::string& FeeStructure::academicYear() const { return year_; }
double FeeStructure::amount() const { return amount_; }

FeeStructure FeeStructure::fromRow(const Row& row) {
    FeeStructure f;
    f.feeId_ = rowutil::integer(row, "fee_id");
    f.programmeId_ = rowutil::integer(row, "programme_id");
    f.year_ = rowutil::str(row, "academic_year");
    f.amount_ = rowutil::num(row, "amount");
    return f;
}

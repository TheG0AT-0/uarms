// FeeStructure.h - the fee charged to a programme for one academic year.
#pragma once
#include <string>
#include "../Common/IDatabase.h"

/** One row of fee_structure: programme + academic year + amount due. */
class FeeStructure {
public:
    FeeStructure() = default;
    /** Creates a fee. Throws ValidationException for a bad year (must look like 2026/2027) or non-positive amount. */
    FeeStructure(long programmeId, std::string academicYear, double amount);

    long feeId() const;
    long programmeId() const;
    const std::string& academicYear() const;
    double amount() const;
    /** Builds a FeeStructure from a database row. */
    static FeeStructure fromRow(const Row& row);

private:
    long feeId_ = 0;
    long programmeId_ = 0;
    std::string year_;
    double amount_ = 0;
};

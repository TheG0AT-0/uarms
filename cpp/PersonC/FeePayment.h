// FeePayment.h - one payment a student made towards a fee.
#pragma once
#include <iosfwd>
#include <string>
#include "../Common/IDatabase.h"

/** One row of fee_payments. */
class FeePayment {
public:
    FeePayment() = default;
    /** Creates a payment. Throws ValidationException if amount <= 0. */
    FeePayment(long studentId, long feeId, double amount, std::string reference);

    long paymentId() const;
    long studentId() const;
    long feeId() const;
    double amount() const;
    const std::string& reference() const;
    const std::string& paidAt() const;
    /** Builds a FeePayment from a database row. */
    static FeePayment fromRow(const Row& row);
    /** Prints "R-001  GHS 400.00  2026-12-05 10:00:00". */
    friend std::ostream& operator<<(std::ostream& os, const FeePayment& p);

private:
    long paymentId_ = 0;
    long studentId_ = 0;
    long feeId_ = 0;
    double amount_ = 0;
    std::string reference_;
    std::string paidAt_;
};

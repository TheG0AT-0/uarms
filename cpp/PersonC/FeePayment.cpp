#include "FeePayment.h"
#include <iomanip>
#include <ostream>
#include "RowUtil.h"
#include "../Common/UarmsException.h"

FeePayment::FeePayment(long studentId, long feeId, double amount, std::string reference)
    : studentId_(studentId), feeId_(feeId), amount_(amount), reference_(std::move(reference)) {
    if (amount_ <= 0) throw ValidationException("Payment amount must be above 0");
}

long FeePayment::paymentId() const { return paymentId_; }
long FeePayment::studentId() const { return studentId_; }
long FeePayment::feeId() const { return feeId_; }
double FeePayment::amount() const { return amount_; }
const std::string& FeePayment::reference() const { return reference_; }
const std::string& FeePayment::paidAt() const { return paidAt_; }

FeePayment FeePayment::fromRow(const Row& row) {
    FeePayment p;
    p.paymentId_ = rowutil::integer(row, "payment_id");
    p.studentId_ = rowutil::integer(row, "student_id");
    p.feeId_ = rowutil::integer(row, "fee_id");
    p.amount_ = rowutil::num(row, "amount");
    p.reference_ = rowutil::str(row, "reference");
    p.paidAt_ = rowutil::str(row, "paid_at");
    return p;
}

std::ostream& operator<<(std::ostream& os, const FeePayment& p) {
    return os << p.reference_ << "  GHS " << std::fixed << std::setprecision(2) << p.amount_ << "  " << p.paidAt_;
}

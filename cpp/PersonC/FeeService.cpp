#include "FeeService.h"
#include <chrono>
#include "Paging.h"
#include "RowUtil.h"
#include "StudentLookup.h"
#include "../Common/UarmsException.h"

using rowutil::integer; using rowutil::num; using rowutil::str;

FeeService::FeeService(IDatabase& db) : db_(db) {}

void FeeService::audit(const UserContext& user, const std::string& action, const std::string& details) {
    db_.execute("INSERT INTO audit_log (user_id, action, details) VALUES (?, ?, ?)",
                {std::to_string(user.userId()), action, details});
}

long FeeService::createFee(const UserContext& user, const FeeStructure& fee) {
    user.requireAdmin("set fees");
    db_.execute("INSERT INTO fee_structure (programme_id, academic_year, amount) VALUES (?, ?, ?)",
                {std::to_string(fee.programmeId()), fee.academicYear(), std::to_string(fee.amount())});
    return static_cast<long>(db_.lastInsertId());
}

std::vector<FeeStructure> FeeService::listFees(const UserContext& user, long programmeId, std::size_t page) {
    user.requireStaff("browse the fee structure");
    auto rows = db_.query(
        "SELECT fee_id, programme_id, academic_year, amount FROM fee_structure "
        "WHERE (? = 0 OR programme_id = ?) ORDER BY academic_year DESC, programme_id" + paging::limitClause(page),
        {std::to_string(programmeId), std::to_string(programmeId)});
    std::vector<FeeStructure> out;
    for (const Row& r : rows) out.push_back(FeeStructure::fromRow(r));
    return out;
}

void FeeService::updateFee(const UserContext& user, long feeId, double newAmount) {
    user.requireAdmin("change fees");
    if (newAmount <= 0) throw ValidationException("Fee amount must be above 0");
    if (db_.query("SELECT 1 AS x FROM fee_structure WHERE fee_id = ?", {std::to_string(feeId)}).empty())
        throw NotFoundException("Fee not found");
    db_.execute("UPDATE fee_structure SET amount = ? WHERE fee_id = ?", {std::to_string(newAmount), std::to_string(feeId)});
    audit(user, "UPDATE_FEE", "fee " + std::to_string(feeId) + " amount " + std::to_string(newAmount));
}

void FeeService::deleteFee(const UserContext& user, long feeId) {
    user.requireAdmin("delete fees");
    if (db_.execute("DELETE FROM fee_structure WHERE fee_id = ?", {std::to_string(feeId)}) == 0)
        throw NotFoundException("Fee not found");
    audit(user, "DELETE_FEE", "fee " + std::to_string(feeId));
}

long FeeService::recordPayment(const UserContext& user, const FeePayment& payment) {
    user.requireAdmin("record payments");
    std::string ref = payment.reference();
    if (ref.empty()) {
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        ref = "PAY-" + std::to_string(ms);
    }
    // One statement checks the balance and inserts, so two clerks cannot overpay together.
    auto sid = std::to_string(payment.studentId());
    auto fid = std::to_string(payment.feeId());
    auto amt = std::to_string(payment.amount());
    unsigned long long added = db_.execute(
        "INSERT INTO fee_payments (student_id, fee_id, amount, reference) "
        "SELECT ?, ?, ?, ? FROM v_fee_balance WHERE student_id = ? AND fee_id = ? AND balance >= ?",
        {sid, fid, amt, ref, sid, fid, amt});
    if (added == 0) throw ValidationException("Payment exceeds the outstanding balance, or this fee does not apply to the student");
    long id = static_cast<long>(db_.lastInsertId());
    audit(user, "RECORD_PAYMENT", "payment " + std::to_string(id) + " student " + sid + " amount " + amt);
    return id;
}

std::vector<FeePayment> FeeService::listPayments(const UserContext& user, long studentId, std::size_t page) {
    if (user.isFaculty()) throw AuthorizationException("Faculty may not view fee payments");
    StudentLookup::requireOwnerOrStaff(user, studentId, "payments");
    auto rows = db_.query(
        "SELECT payment_id, student_id, fee_id, amount, reference, paid_at FROM fee_payments "
        "WHERE student_id = ? ORDER BY paid_at DESC, payment_id DESC" + paging::limitClause(page),
        {std::to_string(studentId)});
    std::vector<FeePayment> out;
    for (const Row& r : rows) out.push_back(FeePayment::fromRow(r));
    return out;
}

void FeeService::updatePayment(const UserContext& user, long paymentId, double newAmount, const std::string& newReference) {
    user.requireAdmin("correct payments");
    if (newAmount <= 0) throw ValidationException("Payment amount must be above 0");
    if (newReference.empty()) throw ValidationException("A payment reference is required");
    auto rows = db_.query(
        "SELECT p.amount AS old_amount, b.balance FROM fee_payments p "
        "JOIN v_fee_balance b ON b.student_id = p.student_id AND b.fee_id = p.fee_id WHERE p.payment_id = ?",
        {std::to_string(paymentId)});
    if (rows.empty()) throw NotFoundException("Payment not found");
    if (newAmount > num(rows[0], "balance") + num(rows[0], "old_amount") + 0.0001)
        throw ValidationException("Corrected amount would exceed the fee due");
    db_.execute("UPDATE fee_payments SET amount = ?, reference = ? WHERE payment_id = ?",
                {std::to_string(newAmount), newReference, std::to_string(paymentId)});
    audit(user, "UPDATE_PAYMENT", "payment " + std::to_string(paymentId) + " amount " + std::to_string(newAmount));
}

void FeeService::deletePayment(const UserContext& user, long paymentId) {
    user.requireAdmin("delete payments");
    if (db_.execute("DELETE FROM fee_payments WHERE payment_id = ?", {std::to_string(paymentId)}) == 0)
        throw NotFoundException("Payment not found");
    audit(user, "DELETE_PAYMENT", "payment " + std::to_string(paymentId));
}

std::vector<FeeBalance> FeeService::balances(const UserContext& user, long studentId) {
    if (user.isFaculty()) throw AuthorizationException("Faculty may not view fee balances");
    StudentLookup::requireOwnerOrStaff(user, studentId, "fee balances");
    auto rows = db_.query(
        "SELECT fee_id, academic_year, amount_due, amount_paid, balance FROM v_fee_balance "
        "WHERE student_id = ? ORDER BY academic_year", {std::to_string(studentId)});
    std::vector<FeeBalance> out;
    for (const Row& r : rows) {
        FeeBalance b;
        b.feeId = integer(r, "fee_id");
        b.academicYear = str(r, "academic_year");
        b.amountDue = num(r, "amount_due");
        b.amountPaid = num(r, "amount_paid");
        b.balance = num(r, "balance");
        out.push_back(b);
    }
    return out;
}

FeeStatementReport FeeService::statement(const UserContext& user, long studentId) {
    auto bal = balances(user, studentId);
    return FeeStatementReport(StudentLookup::find(db_, studentId), std::move(bal));
}

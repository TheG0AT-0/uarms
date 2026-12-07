// FeeService.h - fee setup, payments and fee statements.
#pragma once
#include <vector>
#include "FeePayment.h"
#include "FeeStatementReport.h"
#include "FeeStructure.h"
#include "../Common/IDatabase.h"
#include "Records.h"
#include "cpp\Common\UserContext.h"

/**
 * Business logic for fees. ADMIN manages fees and payments; FACULTY has no access;
 * a STUDENT may only read their own payments and balances.
 */
class FeeService
{
public:
    /** Uses the given connection (not owned; must outlive the service). */
    explicit FeeService(IDatabase &db);

    // ----- Fee structure (CRUD, admin writes) -----
    /** Create: adds a fee for a programme and year; returns the new fee_id. */
    long createFee(const UserContext &user, const FeeStructure &fee);
    /** Read: one page (20) of fees; programmeId 0 means all programmes. Page starts at 1. */
    std::vector<FeeStructure> listFees(const UserContext &user, long programmeId, std::size_t page);
    /** Update: changes the amount of a fee. */
    void updateFee(const UserContext &user, long feeId, double newAmount);
    /** Delete: removes a fee. The database refuses if payments exist for it. */
    void deleteFee(const UserContext &user, long feeId);

    // ----- Payments (CRUD, admin writes) -----
    /** Create: records a payment; returns payment_id. Rejects amounts above the outstanding balance. */
    long recordPayment(const UserContext &user, const FeePayment &payment);
    /** Read: one page (20) of a student's payments, newest first. */
    std::vector<FeePayment> listPayments(const UserContext &user, long studentId, std::size_t page);
    /** Update: corrects a payment's amount/reference (cannot push the total above the fee). */
    void updatePayment(const UserContext &user, long paymentId, double newAmount, const std::string &newReference);
    /** Delete: removes a payment (admin only, audit logged). */
    void deletePayment(const UserContext &user, long paymentId);

    // ----- Reports -----
    /** Read: due / paid / balance for each fee of the student's programme. */
    std::vector<FeeBalance> balances(const UserContext &user, long studentId);
    /** Builds a printable fee statement for a student. */
    FeeStatementReport statement(const UserContext &user, long studentId);

private:
    void audit(const UserContext &user, const std::string &action, const std::string &details);
    IDatabase &db_;
};

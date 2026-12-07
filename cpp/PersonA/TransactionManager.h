#ifndef UARMS_PEOPLE_TRANSACTIONMANAGER_H
#define UARMS_PEOPLE_TRANSACTIONMANAGER_H

#include "../Common/IDatabase.h"

namespace uarms {
namespace people {

/**
 * @class TransactionManager
 * @brief Lightweight nested-transaction helper on top of IDatabase.
 *
 * Only the outermost begin() / commit() / rollback() sends START TRANSACTION,
 * COMMIT, or ROLLBACK to MySQL.
 */
class TransactionManager {
public:
    explicit TransactionManager(IDatabase& db) : m_db(db), m_depth(0) {}

    void begin() {
        if (m_depth == 0) {
            m_db.execute("START TRANSACTION");
        }
        ++m_depth;
    }

    void commit() {
        if (m_depth <= 0) return;
        --m_depth;
        if (m_depth == 0) {
            m_db.execute("COMMIT");
        }
    }

    void rollback() {
        if (m_depth <= 0) return;
        m_depth = 0;
        try {
            m_db.execute("ROLLBACK");
        } catch (...) {
            // Suppress rollback errors during exception unwinding.
        }
    }

    int depth() const { return m_depth; }

private:
    IDatabase& m_db;
    int m_depth;
};

/**
 * @class ScopedTransaction
 * @brief RAII transaction guard; rolls back automatically if commit() is not called.
 */
class ScopedTransaction {
public:
    explicit ScopedTransaction(TransactionManager& tx) : m_tx(tx), m_committed(false) {
        m_tx.begin();
    }

    ~ScopedTransaction() {
        if (!m_committed) {
            m_tx.rollback();
        }
    }

    ScopedTransaction(const ScopedTransaction&) = delete;
    ScopedTransaction& operator=(const ScopedTransaction&) = delete;

    void commit() {
        m_tx.commit();
        m_committed = true;
    }

private:
    TransactionManager& m_tx;
    bool m_committed;
};

} // namespace people
} // namespace uarms

#endif // UARMS_PEOPLE_TRANSACTIONMANAGER_H

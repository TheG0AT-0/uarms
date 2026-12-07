#ifndef UARMS_PEOPLE_ADMINSTAFFREPOSITORY_H
#define UARMS_PEOPLE_ADMINSTAFFREPOSITORY_H

#include <optional>
#include <string>
#include <vector>

#include "../Common/IDatabase.h"
#include "AdminStaff.h"

namespace uarms {
namespace people {

/**
 * @class AdminStaffRepository
 * @brief Create, read, update and soft-delete for the admin_staff table over IDatabase.
 */
class AdminStaffRepository {
public:
    explicit AdminStaffRepository(IDatabase& db);

    int create(const AdminStaff& admin);
    std::optional<AdminStaff> findById(int id);
    std::vector<AdminStaff> search(const std::string& keyword, int page, int& total);
    bool update(const AdminStaff& admin);
    bool deactivate(int id);

private:
    static AdminStaff fromRow(const Row& row);

    IDatabase& m_db;
};

} // namespace people
} // namespace uarms

#endif // UARMS_PEOPLE_ADMINSTAFFREPOSITORY_H

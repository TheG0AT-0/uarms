#ifndef UARMS_PEOPLE_FACULTYREPOSITORY_H
#define UARMS_PEOPLE_FACULTYREPOSITORY_H

#include <optional>
#include <string>
#include <vector>

#include "../Common/IDatabase.h"
#include "Faculty.h"

namespace uarms {
namespace people {

/**
 * @class FacultyRepository
 * @brief Create, read, update and soft-delete for the faculty table over IDatabase.
 */
class FacultyRepository {
public:
    explicit FacultyRepository(IDatabase& db);

    int create(const Faculty& faculty);
    std::optional<Faculty> findById(int id);
    std::vector<Faculty> search(const std::string& keyword, int page, int& total);
    bool update(const Faculty& faculty);
    bool deactivate(int id);

private:
    static Faculty fromRow(const Row& row);

    IDatabase& m_db;
};

} // namespace people
} // namespace uarms

#endif // UARMS_PEOPLE_FACULTYREPOSITORY_H

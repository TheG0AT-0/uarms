#ifndef UARMS_PEOPLE_STUDENTREPOSITORY_H
#define UARMS_PEOPLE_STUDENTREPOSITORY_H

#include <optional>
#include <string>
#include <vector>

#include "../Common/IDatabase.h"
#include "Student.h"

namespace uarms {
namespace people {

/**
 * @class StudentRepository
 * @brief Create, read, update and soft-delete for the students table over IDatabase.
 */
class StudentRepository {
public:
    explicit StudentRepository(IDatabase& db);

    int create(const Student& student);
    std::optional<Student> findById(int id);
    std::vector<Student> search(const std::string& keyword, int page, int& total);
    bool update(const Student& student);
    bool deactivate(int id);

private:
    static Student fromRow(const Row& row);

    IDatabase& m_db;
};

} // namespace people
} // namespace uarms

#endif // UARMS_PEOPLE_STUDENTREPOSITORY_H

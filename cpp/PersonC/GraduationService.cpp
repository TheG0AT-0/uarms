#include "GraduationService.h"
#include "Paging.h"
#include "RowUtil.h"
#include "../Common/UarmsException.h"

GraduationService::GraduationService(IDatabase& db) : db_(db) {}

std::vector<GraduationClass> GraduationService::listClasses(const UserContext& user) {
    user.requireStaff("view graduation classes");
    std::vector<GraduationClass> out;
    for (const Row& r : db_.query("SELECT class_id, name, min_gpa, max_gpa FROM graduation_classes ORDER BY min_gpa DESC"))
        out.push_back(GraduationClass::fromRow(r));
    return out;
}

void GraduationService::ensureNoOverlap(const GraduationClass& cls, long ignoreId) {
    for (const Row& r : db_.query("SELECT class_id, name, min_gpa, max_gpa FROM graduation_classes")) {
        GraduationClass other = GraduationClass::fromRow(r);
        if (other.classId() == ignoreId) continue;
        if (cls.minGpa() <= other.maxGpa() && cls.maxGpa() >= other.minGpa())
            throw ValidationException("GPA range overlaps the existing class " + other.name());
    }
}

void GraduationService::createClass(const UserContext& user, const GraduationClass& cls) {
    user.requireAdmin("change graduation classes");
    ensureNoOverlap(cls, 0);
    db_.execute("INSERT INTO graduation_classes (name, min_gpa, max_gpa) VALUES (?, ?, ?)",
                {cls.name(), std::to_string(cls.minGpa()), std::to_string(cls.maxGpa())});
}

void GraduationService::updateClass(const UserContext& user, long classId, const GraduationClass& cls) {
    user.requireAdmin("change graduation classes");
    if (db_.query("SELECT 1 AS x FROM graduation_classes WHERE class_id = ?", {std::to_string(classId)}).empty())
        throw NotFoundException("Graduation class not found");
    ensureNoOverlap(cls, classId);
    db_.execute("UPDATE graduation_classes SET name = ?, min_gpa = ?, max_gpa = ? WHERE class_id = ?",
                {cls.name(), std::to_string(cls.minGpa()), std::to_string(cls.maxGpa()), std::to_string(classId)});
}

void GraduationService::deleteClass(const UserContext& user, long classId) {
    user.requireAdmin("change graduation classes");
    if (db_.execute("DELETE FROM graduation_classes WHERE class_id = ?", {std::to_string(classId)}) == 0)
        throw NotFoundException("Graduation class not found");
}

std::string GraduationService::classify(const std::vector<GraduationClass>& classes, double gpa) const {
    for (const auto& c : classes) if (c.contains(gpa)) return c.name();
    return "Not qualified";
}

std::vector<GraduateRecord> GraduationService::graduates(const UserContext& user, std::size_t page) {
    user.requireAdmin("view the graduating list");
    std::vector<GraduateRecord> out;
    for (const Row& r : db_.query(
             "SELECT student_number, student_name, programme, credits_earned, cgpa, graduating_class "
             "FROM v_graduation_list ORDER BY cgpa DESC, student_name, student_id" + paging::limitClause(page)))
        out.push_back(GraduateRecord::fromRow(r));
    return out;
}

long GraduationService::graduateCount(const UserContext& user) {
    user.requireAdmin("view the graduating list");
    auto rows = db_.query("SELECT COUNT(*) AS n FROM v_graduation_list");
    return rows.empty() ? 0 : rowutil::integer(rows[0], "n");
}

std::vector<GraduateRecord> GraduationService::allGraduates(const UserContext& user) {
    std::vector<GraduateRecord> all;
    for (std::size_t page = 1;; ++page) {
        auto chunk = graduates(user, page);
        all.insert(all.end(), chunk.begin(), chunk.end());
        if (chunk.size() < paging::kPageSize) break;
    }
    return all;
}

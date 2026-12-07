// GraduationService.h - graduation class setup and the graduating list.
#pragma once
#include <vector>
#include "GraduateRecord.h"
#include "GraduationClass.h"
#include "../Common/IDatabase.h"
#include "cpp\Common\UserContext.h"

/** Manages graduation_classes (admin writes) and produces the graduating list (admin only). */
class GraduationService
{
public:
    /** Uses the given connection (not owned; must outlive the service). */
    explicit GraduationService(IDatabase &db);

    /** Read: all classes, best first. */
    std::vector<GraduationClass> listClasses(const UserContext &user);
    /** Create: adds a class band. Rejects overlaps with existing bands. */
    void createClass(const UserContext &user, const GraduationClass &cls);
    /** Update: changes name and range of an existing class (looked up by classId). */
    void updateClass(const UserContext &user, long classId, const GraduationClass &cls);
    /** Delete: removes a class band. */
    void deleteClass(const UserContext &user, long classId);

    /** Name of the class a GPA earns, or "Not qualified" if no band covers it. */
    std::string classify(const std::vector<GraduationClass> &classes, double gpa) const;

    /** Read: one page (20) of qualified students, best GPA first (admin only). */
    std::vector<GraduateRecord> graduates(const UserContext &user, std::size_t page);
    /** Number of qualified students (for page counts). */
    long graduateCount(const UserContext &user);
    /** Every qualified student, fetched page by page; use for the full printed report (admin only). */
    std::vector<GraduateRecord> allGraduates(const UserContext &user);

private:
    void ensureNoOverlap(const GraduationClass &cls, long ignoreId);
    IDatabase &db_;
};

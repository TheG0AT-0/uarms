#pragma once
#include <string>
#include <vector>
#include "../Common/IDatabase.h"
#include "../Common/cpp\Common\UserContext.h"
#include "Department.h"
#include "Programme.h"
#include "Course.h"
#include "Semester.h"
#include "CourseOffering.h"

// Administrative CRUD for the academic catalogue. All values are bound parameters.
class AcademicService
{
public:
    explicit AcademicService(IDatabase &db);
    std::vector<Department> departments(bool includeInactive = false);
    Department addDepartment(const UserContext &, const std::string &name);
    void renameDepartment(const UserContext &, long id, const std::string &name);
    void setDepartmentActive(const UserContext &, long id, bool active);

    std::vector<Programme> programmes(long departmentId = 0, bool includeInactive = false);
    Programme addProgramme(const UserContext &, long departmentId, const std::string &name, int durationYears);
    void updateProgramme(const UserContext &, long id, long departmentId, const std::string &name, int durationYears);
    void setProgrammeActive(const UserContext &, long id, bool active);
    void assignCourseToProgramme(const UserContext &, long programmeId, long courseId, bool required);
    void removeCourseFromProgramme(const UserContext &, long programmeId, long courseId);

    std::vector<Course> courses(long departmentId = 0, bool includeInactive = false);
    Course addCourse(const UserContext &, long departmentId, const std::string &code, const std::string &title, double credits, long prerequisiteId = 0);
    void updateCourse(const UserContext &, long id, long departmentId, const std::string &code, const std::string &title, double credits, long prerequisiteId = 0);
    void setCourseActive(const UserContext &, long id, bool active);

    std::vector<Semester> semesters();
    Semester addSemester(const UserContext &, const std::string &name, const std::string &startDate, const std::string &endDate, const std::string &registrationOpen, const std::string &registrationClose);
    void updateSemester(const UserContext &, long id, const std::string &name, const std::string &startDate, const std::string &endDate, const std::string &registrationOpen, const std::string &registrationClose);

    std::vector<CourseOffering> offerings(long semesterId = 0);
    CourseOffering addOffering(const UserContext &, long courseId, long semesterId, long facultyId, int capacity);
    void updateOffering(const UserContext &, long id, long facultyId, int capacity, bool active);

private:
    IDatabase &db_;
    static void requireText(const std::string &, const std::string &);
    static void requirePositive(long, const std::string &);
    void audit(const UserContext &, const std::string &, const std::string &);
};

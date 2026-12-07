#pragma once
#include <string>
#include <vector>
#include "../Common/IDatabase.h"
#include "../Common/cpp\Common\UserContext.h"

struct Enrollment
{
    long id = 0, studentId = 0, offeringId = 0;
    std::string status, studentNumber, studentName, courseCode, courseTitle, semesterName;
};

// Registration is delegated to the team's SQL procedures; those procedures enforce the
// transactional capacity, prerequisite, credit-limit, role and registration-window rules.
class RegistrationService
{
public:
    explicit RegistrationService(IDatabase &db);
    void registerStudent(const UserContext &user, long studentId, long offeringId, const std::string &onDate = "");
    void dropCourse(const UserContext &user, long studentId, long offeringId, const std::string &onDate = "");
    std::vector<Enrollment> studentEnrollments(const UserContext &user, long studentId, long semesterId = 0);
    std::vector<Enrollment> offeringEnrollments(const UserContext &user, long offeringId);

private:
    IDatabase &db_;
    static Enrollment fromRow(const Row &row);
};

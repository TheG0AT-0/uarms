// StudentLookup.h - loads the identity block of a student for reports.
#pragma once
#include "../Common/IDatabase.h"
#include "Records.h"
#include "cpp\Common\UserContext.h"

/** Reads basic student details (number, name, programme) from the database. */
class StudentLookup
{
public:
    /** Returns the student's details. Throws NotFoundException if the id does not exist. */
    static StudentInfo find(IDatabase &db, long studentId);
    /** Throws AuthorizationException if a STUDENT asks about anyone but themselves. Staff always pass. */
    static void requireOwnerOrStaff(const UserContext &user, long studentId, const std::string &what);
};

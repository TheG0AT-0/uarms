#pragma once
#include <string>
#include "../Common/IDatabase.h"
class Semester {
public:
    long id=0; std::string name, startDate, endDate, registrationOpen, registrationClose;
    static Semester fromRow(const Row& row);
};

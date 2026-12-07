#pragma once
#include <string>
#include "../Common/IDatabase.h"
class Course {
public:
    long id=0, departmentId=0, prerequisiteId=0; double credits=0; bool active=true;
    std::string code, title;
    static Course fromRow(const Row& row);
};

#pragma once
#include <string>
#include "../Common/IDatabase.h"
class Programme {
public:
    long id=0, departmentId=0; int durationYears=4; bool active=true; std::string name;
    static Programme fromRow(const Row& row);
};

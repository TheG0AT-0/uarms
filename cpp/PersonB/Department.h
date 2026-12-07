#pragma once
#include <string>
#include "../Common/IDatabase.h"

class Department {
public:
    long id = 0;
    std::string name;
    bool active = true;
    static Department fromRow(const Row& row);
};

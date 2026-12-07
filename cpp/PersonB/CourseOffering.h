#pragma once
#include "../Common/IDatabase.h"
class CourseOffering {
public:
    long id=0, courseId=0, semesterId=0, facultyId=0; int capacity=60; bool active=true;
    static CourseOffering fromRow(const Row& row);
};

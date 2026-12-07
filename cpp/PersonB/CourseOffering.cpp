#include "CourseOffering.h"
#include "../PersonC/RowUtil.h"
CourseOffering CourseOffering::fromRow(const Row& r) { CourseOffering o; o.id=rowutil::integer(r,"offering_id"); o.courseId=rowutil::integer(r,"course_id"); o.semesterId=rowutil::integer(r,"semester_id"); o.facultyId=rowutil::integer(r,"faculty_id"); o.capacity=(int)rowutil::integer(r,"capacity"); o.active=rowutil::integer(r,"is_active")!=0; return o; }

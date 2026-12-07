#include "Course.h"
#include "../PersonC/RowUtil.h"
Course Course::fromRow(const Row& r) { Course c; c.id=rowutil::integer(r,"course_id"); c.departmentId=rowutil::integer(r,"department_id"); c.prerequisiteId=rowutil::integer(r,"prerequisite_id"); c.code=rowutil::str(r,"course_code"); c.title=rowutil::str(r,"title"); c.credits=rowutil::num(r,"credits"); c.active=rowutil::integer(r,"is_active")!=0; return c; }

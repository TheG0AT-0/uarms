#include "Department.h"
#include "../PersonC/RowUtil.h"
Department Department::fromRow(const Row& row) {
    Department d; d.id=rowutil::integer(row,"department_id"); d.name=rowutil::str(row,"name");
    d.active=rowutil::integer(row,"is_active") != 0; return d;
}

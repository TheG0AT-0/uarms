#include "Programme.h"
#include "../PersonC/RowUtil.h"
Programme Programme::fromRow(const Row& r) { Programme p; p.id=rowutil::integer(r,"programme_id"); p.departmentId=rowutil::integer(r,"department_id"); p.name=rowutil::str(r,"name"); p.durationYears=(int)rowutil::integer(r,"duration_years"); p.active=rowutil::integer(r,"is_active")!=0; return p; }

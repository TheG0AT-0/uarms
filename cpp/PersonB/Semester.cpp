#include "Semester.h"
#include "../PersonC/RowUtil.h"
Semester Semester::fromRow(const Row& r) { Semester s; s.id=rowutil::integer(r,"semester_id"); s.name=rowutil::str(r,"name"); s.startDate=rowutil::str(r,"start_date"); s.endDate=rowutil::str(r,"end_date"); s.registrationOpen=rowutil::str(r,"registration_open"); s.registrationClose=rowutil::str(r,"registration_close"); return s; }

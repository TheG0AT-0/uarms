#include "AcademicService.h"
#include "../Common/UarmsException.h"
#include "../Common/RowUtil.h"
#include <cmath>

AcademicService::AcademicService(IDatabase &db) : db_(db) {}
void AcademicService::requireText(const std::string &s, const std::string &field)
{
  if (s.empty())
    throw ValidationException(field + " is required");
}
void AcademicService::requirePositive(long n, const std::string &field)
{
  if (n <= 0)
    throw ValidationException(field + " must be greater than zero");
}
void AcademicService::audit(const UserContext &u, const std::string &action, const std::string &details) { db_.execute("INSERT INTO audit_log (user_id, action, details) VALUES (?, ?, ?)", {std::to_string(u.userId()), action, details}); }

std::vector<Department> AcademicService::departments(bool inactive)
{
  auto rows = db_.query("SELECT department_id,name,is_active FROM departments" + (inactive ? std::string() : " WHERE is_active=1") + " ORDER BY name");
  std::vector<Department> v;
  for (auto &r : rows)
    v.push_back(Department::fromRow(r));
  return v;
}
Department AcademicService::addDepartment(const UserContext &u, const std::string &name)
{
  u.requireAdmin("add departments");
  requireText(name, "Department name");
  db_.execute("INSERT INTO departments(name) VALUES(?)", {name});
  long id = (long)db_.lastInsertId();
  audit(u, "ADD_DEPARTMENT", name);
  auto r = db_.query("SELECT department_id,name,is_active FROM departments WHERE department_id=?", {std::to_string(id)});
  return Department::fromRow(r.at(0));
}
void AcademicService::renameDepartment(const UserContext &u, long id, const std::string &name)
{
  u.requireAdmin("update departments");
  requirePositive(id, "Department ID");
  requireText(name, "Department name");
  if (!db_.execute("UPDATE departments SET name=? WHERE department_id=?", {name, std::to_string(id)}))
    throw NotFoundException("Department not found");
  audit(u, "UPDATE_DEPARTMENT", std::to_string(id));
}
void AcademicService::setDepartmentActive(const UserContext &u, long id, bool a)
{
  u.requireAdmin("change department status");
  requirePositive(id, "Department ID");
  if (!db_.execute("UPDATE departments SET is_active=? WHERE department_id=?", {a ? "1" : "0", std::to_string(id)}))
    throw NotFoundException("Department not found or unchanged");
  audit(u, "SET_DEPARTMENT_ACTIVE", std::to_string(id));
}

std::vector<Programme> AcademicService::programmes(long dep, bool inactive)
{
  std::string q = "SELECT programme_id,department_id,name,duration_years,is_active FROM programmes";
  std::vector<std::string> p;
  if (dep > 0)
  {
    q += " WHERE department_id=?";
    p.push_back(std::to_string(dep));
    if (!inactive)
      q += " AND is_active=1";
  }
  else if (!inactive)
    q += " WHERE is_active=1";
  q += " ORDER BY name";
  auto rows = db_.query(q, p);
  std::vector<Programme> v;
  for (auto &r : rows)
    v.push_back(Programme::fromRow(r));
  return v;
}
Programme AcademicService::addProgramme(const UserContext &u, long dep, const std::string &name, int years)
{
  u.requireAdmin("add programmes");
  requirePositive(dep, "Department ID");
  requireText(name, "Programme name");
  if (years < 1 || years > 10)
    throw ValidationException("Duration must be between 1 and 10 years");
  db_.execute("INSERT INTO programmes(department_id,name,duration_years) VALUES(?,?,?)", {std::to_string(dep), name, std::to_string(years)});
  long id = (long)db_.lastInsertId();
  audit(u, "ADD_PROGRAMME", name);
  return Programme::fromRow(db_.query("SELECT programme_id,department_id,name,duration_years,is_active FROM programmes WHERE programme_id=?", {std::to_string(id)}).at(0));
}
void AcademicService::updateProgramme(const UserContext &u, long id, long dep, const std::string &name, int years)
{
  u.requireAdmin("update programmes");
  requirePositive(id, "Programme ID");
  requirePositive(dep, "Department ID");
  requireText(name, "Programme name");
  if (years < 1 || years > 10)
    throw ValidationException("Duration must be between 1 and 10 years");
  if (!db_.execute("UPDATE programmes SET department_id=?,name=?,duration_years=? WHERE programme_id=?", {std::to_string(dep), name, std::to_string(years), std::to_string(id)}))
    throw NotFoundException("Programme not found or unchanged");
  audit(u, "UPDATE_PROGRAMME", std::to_string(id));
}
void AcademicService::setProgrammeActive(const UserContext &u, long id, bool a)
{
  u.requireAdmin("change programme status");
  requirePositive(id, "Programme ID");
  if (!db_.execute("UPDATE programmes SET is_active=? WHERE programme_id=?", {a ? "1" : "0", std::to_string(id)}))
    throw NotFoundException("Programme not found or unchanged");
  audit(u, "SET_PROGRAMME_ACTIVE", std::to_string(id));
}
void AcademicService::assignCourseToProgramme(const UserContext &u, long pid, long cid, bool req)
{
  u.requireAdmin("assign courses to programmes");
  requirePositive(pid, "Programme ID");
  requirePositive(cid, "Course ID");
  db_.execute("INSERT INTO programme_courses(programme_id,course_id,is_required) VALUES(?,?,?) ON DUPLICATE KEY UPDATE is_required=VALUES(is_required)", {std::to_string(pid), std::to_string(cid), req ? "1" : "0"});
  audit(u, "ASSIGN_PROGRAMME_COURSE", std::to_string(pid) + ":" + std::to_string(cid));
}
void AcademicService::removeCourseFromProgramme(const UserContext &u, long pid, long cid)
{
  u.requireAdmin("remove programme courses");
  if (!db_.execute("DELETE FROM programme_courses WHERE programme_id=? AND course_id=?", {std::to_string(pid), std::to_string(cid)}))
    throw NotFoundException("Programme-course link not found");
  audit(u, "REMOVE_PROGRAMME_COURSE", std::to_string(pid) + ":" + std::to_string(cid));
}

std::vector<Course> AcademicService::courses(long dep, bool inactive)
{
  std::string q = "SELECT course_id,department_id,course_code,title,credits,prerequisite_id,is_active FROM courses";
  std::vector<std::string> p;
  if (dep > 0)
  {
    q += " WHERE department_id=?";
    p.push_back(std::to_string(dep));
    if (!inactive)
      q += " AND is_active=1";
  }
  else if (!inactive)
    q += " WHERE is_active=1";
  q += " ORDER BY course_code";
  auto rows = db_.query(q, p);
  std::vector<Course> v;
  for (auto &r : rows)
    v.push_back(Course::fromRow(r));
  return v;
}
Course AcademicService::addCourse(const UserContext &u, long dep, const std::string &code, const std::string &title, double credits, long pre)
{
  u.requireAdmin("add courses");
  requirePositive(dep, "Department ID");
  requireText(code, "Course code");
  requireText(title, "Course title");
  if (credits <= 0 || credits > 99.9)
    throw ValidationException("Credits must be greater than 0 and no more than 99.9");
  if (pre < 0)
    throw ValidationException("Invalid prerequisite ID");
  db_.execute("INSERT INTO courses(department_id,course_code,title,credits,prerequisite_id) VALUES(?,?,?,?,NULLIF(?, ''))", {std::to_string(dep), code, title, std::to_string(credits), pre ? std::to_string(pre) : std::string()});
  long id = (long)db_.lastInsertId();
  audit(u, "ADD_COURSE", code);
  return Course::fromRow(db_.query("SELECT course_id,department_id,course_code,title,credits,prerequisite_id,is_active FROM courses WHERE course_id=?", {std::to_string(id)}).at(0));
}
void AcademicService::updateCourse(const UserContext &u, long id, long dep, const std::string &code, const std::string &title, double credits, long pre)
{
  u.requireAdmin("update courses");
  requirePositive(id, "Course ID");
  requirePositive(dep, "Department ID");
  requireText(code, "Course code");
  requireText(title, "Course title");
  if (credits <= 0 || credits > 99.9)
    throw ValidationException("Credits must be greater than 0 and no more than 99.9");
  if (pre == id)
    throw ValidationException("A course cannot be its own prerequisite");
  if (pre < 0)
    throw ValidationException("Invalid prerequisite ID");
  if (!db_.execute("UPDATE courses SET department_id=?,course_code=?,title=?,credits=?,prerequisite_id=NULLIF(?, '') WHERE course_id=?", {std::to_string(dep), code, title, std::to_string(credits), pre ? std::to_string(pre) : std::string(), std::to_string(id)}))
    throw NotFoundException("Course not found or unchanged");
  audit(u, "UPDATE_COURSE", std::to_string(id));
}
void AcademicService::setCourseActive(const UserContext &u, long id, bool a)
{
  u.requireAdmin("change course status");
  requirePositive(id, "Course ID");
  if (!db_.execute("UPDATE courses SET is_active=? WHERE course_id=?", {a ? "1" : "0", std::to_string(id)}))
    throw NotFoundException("Course not found or unchanged");
  audit(u, "SET_COURSE_ACTIVE", std::to_string(id));
}

std::vector<Semester> AcademicService::semesters()
{
  auto rows = db_.query("SELECT semester_id,name,DATE_FORMAT(start_date,'%Y-%m-%d') start_date,DATE_FORMAT(end_date,'%Y-%m-%d') end_date,IFNULL(DATE_FORMAT(registration_open,'%Y-%m-%d'),'') registration_open,IFNULL(DATE_FORMAT(registration_close,'%Y-%m-%d'),'') registration_close FROM semesters ORDER BY start_date DESC");
  std::vector<Semester> v;
  for (auto &r : rows)
    v.push_back(Semester::fromRow(r));
  return v;
}
Semester AcademicService::addSemester(const UserContext &u, const std::string &name, const std::string &start, const std::string &end, const std::string &open, const std::string &close)
{
  u.requireAdmin("add semesters");
  requireText(name, "Semester name");
  requireText(start, "Start date");
  requireText(end, "End date");
  if (end <= start)
    throw ValidationException("Semester end date must be after its start date");
  if ((open.empty()) != (close.empty()) || (!open.empty() && (close < open)))
    throw ValidationException("Provide both registration dates, with closing date on or after opening date");
  db_.execute("INSERT INTO semesters(name,start_date,end_date,registration_open,registration_close) VALUES(?,?,?,NULLIF(?, ''),NULLIF(?, ''))", {name, start, end, open, close});
  long id = (long)db_.lastInsertId();
  audit(u, "ADD_SEMESTER", name);
  return Semester::fromRow(db_.query("SELECT semester_id,name,DATE_FORMAT(start_date,'%Y-%m-%d') start_date,DATE_FORMAT(end_date,'%Y-%m-%d') end_date,IFNULL(DATE_FORMAT(registration_open,'%Y-%m-%d'),'') registration_open,IFNULL(DATE_FORMAT(registration_close,'%Y-%m-%d'),'') registration_close FROM semesters WHERE semester_id=?", {std::to_string(id)}).at(0));
}
void AcademicService::updateSemester(const UserContext &u, long id, const std::string &name, const std::string &start, const std::string &end, const std::string &open, const std::string &close)
{
  u.requireAdmin("update semesters");
  requirePositive(id, "Semester ID");
  requireText(name, "Semester name");
  requireText(start, "Start date");
  requireText(end, "End date");
  if (end <= start)
    throw ValidationException("Semester end date must be after its start date");
  if ((open.empty()) != (close.empty()) || (!open.empty() && close < open))
    throw ValidationException("Provide both registration dates, with closing date on or after opening date");
  if (!db_.execute("UPDATE semesters SET name=?, start_date=?, end_date=?, registration_open=NULLIF(?, ''), registration_close=NULLIF(?, '') WHERE semester_id=?", {name, start, end, open, close, std::to_string(id)}))
    throw NotFoundException("Semester not found or unchanged");
  audit(u, "UPDATE_SEMESTER", std::to_string(id));
}

std::vector<CourseOffering> AcademicService::offerings(long sem)
{
  std::string q = "SELECT offering_id,course_id,semester_id,faculty_id,capacity,is_active FROM course_offerings";
  std::vector<std::string> p;
  if (sem > 0)
  {
    q += " WHERE semester_id=?";
    p.push_back(std::to_string(sem));
  }
  q += " ORDER BY semester_id,course_id";
  auto rows = db_.query(q, p);
  std::vector<CourseOffering> v;
  for (auto &r : rows)
    v.push_back(CourseOffering::fromRow(r));
  return v;
}
CourseOffering AcademicService::addOffering(const UserContext &u, long course, long sem, long faculty, int capacity)
{
  u.requireAdmin("create course offerings");
  requirePositive(course, "Course ID");
  requirePositive(sem, "Semester ID");
  if (faculty < 0)
    throw ValidationException("Invalid faculty ID");
  if (capacity < 1)
    throw ValidationException("Capacity must be at least 1");
  db_.execute("INSERT INTO course_offerings(course_id,semester_id,faculty_id,capacity) VALUES(?,?,NULLIF(?, ''),?)", {std::to_string(course), std::to_string(sem), faculty ? std::to_string(faculty) : std::string(), std::to_string(capacity)});
  long id = (long)db_.lastInsertId();
  audit(u, "ADD_COURSE_OFFERING", std::to_string(id));
  return CourseOffering::fromRow(db_.query("SELECT offering_id,course_id,semester_id,faculty_id,capacity,is_active FROM course_offerings WHERE offering_id=?", {std::to_string(id)}).at(0));
}
void AcademicService::updateOffering(const UserContext &u, long id, long faculty, int capacity, bool active)
{
  u.requireAdmin("update course offerings");
  requirePositive(id, "Offering ID");
  if (faculty < 0 || capacity < 1)
    throw ValidationException("Faculty ID cannot be negative and capacity must be positive");
  if (!db_.execute("UPDATE course_offerings SET faculty_id=NULLIF(?, ''),capacity=?,is_active=? WHERE offering_id=?", {faculty ? std::to_string(faculty) : std::string(), std::to_string(capacity), active ? "1" : "0", std::to_string(id)}))
    throw NotFoundException("Course offering not found or unchanged");
  audit(u, "UPDATE_COURSE_OFFERING", std::to_string(id));
}

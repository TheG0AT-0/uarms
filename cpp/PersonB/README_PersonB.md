# Person B - Academics (backend)

This folder implements the Academics module against the existing UARMS schema and shared `IDatabase` interface.

## Included
- Catalogue models: Department, Programme, Course, Semester, CourseOffering.
- `AcademicService`: ADMIN-only catalogue CRUD, programme-course mapping, and audit entries.
- `RegistrationService`: registration, dropping and enrollment queries.

## Dependencies / integration
- Uses `../Common/IDatabase.h`, `../Common/UarmsException.h` and Person C's `../Common/cpp\Common\UserContext.h` / `RowUtil.h`.
- Do not duplicate the database connection or UserContext.
- Add every `.cpp` in this folder to the Visual Studio C++/CLI project. Ensure the project includes `cpp` as an include directory and builds the shared database source as described in `cpp/Common/README_SharedDatabase.md`.
- Person A's login must create the shared `UserContext` and pass it to services.
- The service expects `sql/07_academic_logic.sql` to have been run after the base schema and Person C's grading procedures/tables.
- Registration procedures `sp_register_student` and `sp_drop_enrollment` are called exactly as defined in `sql/07_academic_logic.sql`. These procedures own the transaction and enforce capacity, prerequisites, registration dates, role restrictions and the 18-credit limit.

## Important
This is the C++ backend, not the Windows Forms screens. Forms should call these services; they should not execute SQL directly. The current project contains no form design or build project file, so GUI wiring and full Visual Studio compilation must be completed/tested in the team's project. Database SQL errors are surfaced by the shared database implementation.

## Date format
Pass dates as `YYYY-MM-DD`. Empty registration dates let the stored procedure use the database's current date.

## Soft deletion
Departments, programmes and courses are deactivated using `set...Active`; they are not physically deleted because other tables may reference them.

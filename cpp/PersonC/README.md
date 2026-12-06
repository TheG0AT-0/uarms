# Person C - Results & Fees (UARMS)

## Database (run after 01-04, in this order; 00_create_app_user.sql once as root)
1. sql/05_scale_seed_grades.sql
2. sql/05_scale_seed_graduation.sql
3. sql/06_results_fees_logic.sql   (views + sp_assign_grade + sp_delete_grade)

## C++ (folder cpp/PersonC - copy into the project as the Person C folder)
Layers: Forms (to write) -> Services -> IDatabase -> team's shared database class.
- Common/ (shared by all three people, see Common/README_SharedDatabase.md)
- IDatabase.h      the only door to MySQL. Plug in the team's shared DB class by writing one small
                   adapter class `class TeamDbAdapter : public IDatabase` that forwards
                   query()/execute()/lastInsertId() to it (prepared statements, values as parameters).
- UserContext      who is logged in (userId, role, studentId/facultyId). Login (Person A) creates it.
- Models           Grade, GradeScale(+Entry), FeeStructure, FeePayment, GraduationClass,
                   Transcript(+Line), GraduateRecord
- Services         GradeService, FeeService, GraduationService, TranscriptService
- Reports          Report (abstract) <- TranscriptReport, GraduatingListReport, FeeStatementReport
- Forms call services only, e.g.  GradeService(db).assignGrade(user, enrollmentId, 85, "reason");
  Report text goes into a RichTextBox: `reportObj.render()`; save with `saveToFile(path)`.

## Tests (not part of submission)
cpp/tests/test_person_c.cpp   49 checks against a real database (uses MariaDbDatabase.h, test only)
test/c_smoke_test.sql, test/c_perf_10000_students.sql (10,000 students, 60,000 grades)
Measured: graduating list over 10,000 students ~0.6 s; one student's transcript/fees ~0.01 s.

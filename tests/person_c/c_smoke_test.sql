USE uarms_db;
-- Small fixture to prove Person C logic. Delete with: DROP DATABASE uarms_db; and rebuild.
INSERT INTO departments (name) VALUES ('Computer Science');
INSERT INTO programmes (department_id, name) VALUES (1, 'BSc Computer Science');
INSERT INTO courses (department_id, course_code, title, credits) VALUES (1,'CS101','Intro',3),(1,'CS102','Data Structures',4);
INSERT INTO programme_courses (programme_id, course_id) VALUES (1,1),(1,2);
INSERT INTO semesters (name, start_date, end_date) VALUES ('2026 Sem1','2026-01-15','2026-05-15');
INSERT INTO students (student_number, first_name, last_name, email, programme_id) VALUES
 ('S1','Ama','Mensah','ama@x.edu',1),('S2','Kofi','Boateng','kofi@x.edu',1);
INSERT INTO faculty (staff_number, first_name, last_name, email, department_id) VALUES ('F1','Esi','Owusu','esi@x.edu',1),('F2','Yaw','Asare','yaw@x.edu',1);
INSERT INTO admin_staff (staff_number, first_name, last_name, email) VALUES ('A1','Ad','Min','ad@x.edu');
INSERT INTO users (username,password_hash,role,faculty_id) VALUES ('esi','x','FACULTY',1),('yaw','x','FACULTY',2);
INSERT INTO users (username,password_hash,role,admin_id) VALUES ('admin','x','ADMIN',1);
INSERT INTO course_offerings (course_id, semester_id, faculty_id) VALUES (1,1,1),(2,1,1);
INSERT INTO enrollments (student_id, offering_id) VALUES (1,1),(1,2),(2,1),(2,2);
CALL sp_assign_grade(1, 85, 1, 'initial');   -- Ama CS101 A
CALL sp_assign_grade(2, 72, 1, 'initial');   -- Ama CS102 B
CALL sp_assign_grade(3, 40, 1, 'initial');   -- Kofi CS101 F
CALL sp_assign_grade(4, 90, 3, 'initial');   -- Kofi CS102 A by admin
CALL sp_assign_grade(3, 62, 1, 'remark');    -- Kofi CS101 -> C
SELECT * FROM v_transcript ORDER BY student_id, course_code;
SELECT * FROM v_student_gpa;
SELECT * FROM v_graduation_list;
SELECT * FROM grade_history;
INSERT INTO fee_structure (programme_id, academic_year, amount) VALUES (1,'2026/2027',1000);
INSERT INTO fee_payments (student_id, fee_id, amount, reference) VALUES (1,1,1000,'R1'),(2,1,400,'R2');
SELECT * FROM v_fee_balance;
-- Must fail: faculty 2 grading offering taught by faculty 1; score out of range
CALL sp_assign_grade(1, 50, 2, 'x');

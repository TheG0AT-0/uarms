USE uarms_db;
INSERT INTO departments (name) VALUES ('Computer Science');
INSERT INTO programmes (department_id, name) VALUES (1, 'BSc Computer Science');
INSERT INTO courses (department_id, course_code, title, credits) VALUES (1,'CS101','Intro to Programming',3),(1,'CS102','Data Structures',4),(1,'CS201','Databases',3);
INSERT INTO programme_courses (programme_id, course_id) VALUES (1,1),(1,2);
INSERT INTO semesters (name, start_date, end_date) VALUES ('2026 Sem1','2026-01-15','2026-05-15'),('2026 Sem2','2026-08-15','2026-12-15');
INSERT INTO students (student_number, first_name, last_name, email, programme_id) VALUES
 ('S001','Ama','Mensah','ama@x.edu',1),('S002','Kofi','Boateng','kofi@x.edu',1),('S003','Efua','Dadzie','efua@x.edu',1);
INSERT INTO faculty (staff_number, first_name, last_name, email, department_id) VALUES ('F1','Esi','Owusu','esi@x.edu',1),('F2','Yaw','Asare','yaw@x.edu',1);
INSERT INTO admin_staff (staff_number, first_name, last_name, email) VALUES ('A1','Ad','Min','ad@x.edu');
INSERT INTO users (username,password_hash,role,admin_id) VALUES ('admin','x','ADMIN',1);
INSERT INTO users (username,password_hash,role,faculty_id) VALUES ('esi','x','FACULTY',1),('yaw','x','FACULTY',2);
INSERT INTO users (username,password_hash,role,student_id) VALUES ('ama','x','STUDENT',1),('kofi','x','STUDENT',2);
INSERT INTO course_offerings (course_id, semester_id, faculty_id) VALUES (1,1,1),(2,1,1),(3,2,2);
INSERT INTO enrollments (student_id, offering_id) VALUES (1,1),(1,2),(2,1),(2,2),(3,1),(1,3);
INSERT INTO fee_structure (programme_id, academic_year, amount) VALUES (1,'2026/2027',1000);

USE uarms_db;
-- Person C scalability test data: 10,000 students x 6 graded courses (60,000 grades) + fees.
-- Self-contained (own department/programme/courses). Works on MySQL 5.7+/8 and MariaDB (no CTE needed).

INSERT INTO departments (name) VALUES ('Perf Department');
SET @dept = LAST_INSERT_ID();
INSERT INTO programmes (department_id, name) VALUES (@dept, 'Perf Programme');
SET @prog = LAST_INSERT_ID();
INSERT INTO semesters (name, start_date, end_date) VALUES ('Perf Semester','2025-01-10','2025-05-10');
SET @sem = LAST_INSERT_ID();
INSERT INTO faculty (staff_number, first_name, last_name, email, department_id) VALUES ('PF-F1','Perf','Lecturer','perf.f@x.edu',@dept);
SET @fac = LAST_INSERT_ID();

INSERT INTO courses (department_id, course_code, title, credits) VALUES
 (@dept,'PF101','Perf Course 1',3),(@dept,'PF102','Perf Course 2',3),(@dept,'PF103','Perf Course 3',4),
 (@dept,'PF104','Perf Course 4',3),(@dept,'PF105','Perf Course 5',3),(@dept,'PF106','Perf Course 6',2);
INSERT INTO programme_courses (programme_id, course_id, is_required)
 SELECT @prog, course_id, 1 FROM courses WHERE course_code IN ('PF101','PF102','PF103','PF104');
INSERT INTO course_offerings (course_id, semester_id, faculty_id, capacity)
 SELECT course_id, @sem, @fac, 20000 FROM courses WHERE course_code LIKE 'PF1%';

INSERT INTO students (student_number, first_name, last_name, email, programme_id)
SELECT CONCAT('P', LPAD(i, 5, '0')), CONCAT('First', i), CONCAT('Last', i), CONCAT('p', i, '@perf.edu'), @prog FROM (
  SELECT a.d + 10*b.d + 100*c.d + 1000*e.d + 1 AS i
  FROM (SELECT 0 d UNION SELECT 1 UNION SELECT 2 UNION SELECT 3 UNION SELECT 4 UNION SELECT 5 UNION SELECT 6 UNION SELECT 7 UNION SELECT 8 UNION SELECT 9) a,
       (SELECT 0 d UNION SELECT 1 UNION SELECT 2 UNION SELECT 3 UNION SELECT 4 UNION SELECT 5 UNION SELECT 6 UNION SELECT 7 UNION SELECT 8 UNION SELECT 9) b,
       (SELECT 0 d UNION SELECT 1 UNION SELECT 2 UNION SELECT 3 UNION SELECT 4 UNION SELECT 5 UNION SELECT 6 UNION SELECT 7 UNION SELECT 8 UNION SELECT 9) c,
       (SELECT 0 d UNION SELECT 1 UNION SELECT 2 UNION SELECT 3 UNION SELECT 4 UNION SELECT 5 UNION SELECT 6 UNION SELECT 7 UNION SELECT 8 UNION SELECT 9) e) nums;

INSERT INTO enrollments (student_id, offering_id, status)
SELECT s.student_id, o.offering_id, 'COMPLETED'
FROM students s CROSS JOIN course_offerings o WHERE s.student_number LIKE 'P%' AND o.semester_id = @sem;

-- Pseudo-random scores 35-100 (about 1 in 12 fail), letter from the scale
INSERT INTO grades (enrollment_id, score, letter_grade)
SELECT x.enrollment_id, x.score, gs.letter_grade FROM (
  SELECT e.enrollment_id, ROUND(35 + RAND(e.enrollment_id) * 65, 2) AS score
  FROM enrollments e JOIN students s ON s.student_id = e.student_id WHERE s.student_number LIKE 'P%') x
JOIN grade_scale gs ON x.score BETWEEN gs.min_score AND gs.max_score;

INSERT INTO fee_structure (programme_id, academic_year, amount) VALUES (@prog, '2025/2026', 5000);
INSERT INTO fee_payments (student_id, fee_id, amount, reference)
SELECT student_id, LAST_INSERT_ID(), 2500, CONCAT('PERF-', student_id) FROM students WHERE student_number LIKE 'P%';

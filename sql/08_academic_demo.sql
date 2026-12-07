USE uarms_db;

-- Person B: optional demo data for the Academics screens. Safe to re-run.
-- Uses the current date, so the registration window is always open when you test.
INSERT INTO departments (name) VALUES ('Computer Science') ON DUPLICATE KEY UPDATE name = name;

INSERT INTO programmes (department_id, name, duration_years)
SELECT department_id, 'BSc Computer Science', 4 FROM departments WHERE name = 'Computer Science'
ON DUPLICATE KEY UPDATE name = name;

INSERT IGNORE INTO courses (department_id, course_code, title, credits, prerequisite_id)
SELECT department_id, 'CS101', 'Introduction to Computing', 3, NULL FROM departments WHERE name = 'Computer Science';
INSERT IGNORE INTO courses (department_id, course_code, title, credits, prerequisite_id)
SELECT d.department_id, 'CS213', 'Object Oriented Programming', 3, c.course_id
FROM departments d JOIN courses c ON c.course_code = 'CS101' WHERE d.name = 'Computer Science';
INSERT IGNORE INTO courses (department_id, course_code, title, credits, prerequisite_id)
SELECT d.department_id, 'CS313', 'Intermediate Computer Programming', 3, c.course_id
FROM departments d JOIN courses c ON c.course_code = 'CS213' WHERE d.name = 'Computer Science';
INSERT IGNORE INTO courses (department_id, course_code, title, credits, prerequisite_id)
SELECT department_id, 'CS330', 'Hardware and Systems Fundamentals', 3, NULL FROM departments WHERE name = 'Computer Science';

INSERT INTO programme_courses (programme_id, course_id, is_required)
SELECT p.programme_id, c.course_id, 1 FROM programmes p JOIN courses c
WHERE p.name = 'BSc Computer Science' AND c.course_code IN ('CS101', 'CS213', 'CS313', 'CS330')
ON DUPLICATE KEY UPDATE is_required = is_required;

INSERT INTO semesters (name, start_date, end_date, registration_open, registration_close)
VALUES ('Demo Semester', DATE_ADD(CURDATE(), INTERVAL 14 DAY), DATE_ADD(CURDATE(), INTERVAL 120 DAY),
        DATE_SUB(CURDATE(), INTERVAL 30 DAY), DATE_ADD(CURDATE(), INTERVAL 30 DAY))
ON DUPLICATE KEY UPDATE name = name;

-- No lecturer yet (faculty_id NULL): assign one from the Offerings screen once Person A's faculty exist.
INSERT INTO course_offerings (course_id, semester_id, faculty_id, capacity)
SELECT c.course_id, s.semester_id, NULL, 60 FROM courses c JOIN semesters s
WHERE s.name = 'Demo Semester' AND c.course_code IN ('CS101', 'CS213', 'CS313', 'CS330')
ON DUPLICATE KEY UPDATE capacity = capacity;
-- =====================================================================
-- test_seed_a.sql  (Person A) - small stub data for solo testing.
-- Run after 01_people.sql and 07_default_admin.sql. Safe to re-run (INSERT IGNORE).
--
-- Logins (all use password  Test@1234 ; admin uses Admin@123):
--   admin     ADMIN     (created by 01_people.sql)
--   f0001     FACULTY   Kwame Mensah
--   f0002     FACULTY   ...
--   <student_number>    STUDENT  (username is the student number)
--
-- programme_id = 1 and department_id = 1 assume Person B's seed exists
-- once 04_foreign_keys.sql has been run. For integration, use
-- 05_scale_seed_a.sql instead (these rows are the same as its first rows,
-- so running both is harmless).
-- =====================================================================
USE uarms_db;
SET @pw_hash = 'sha256$0f1e2d3c4b5a6978$dd63989e6446caa6c58526d9de5167588ac16654304cf01dafe2968be463fa09';

INSERT IGNORE INTO faculty
  (faculty_id, staff_number, first_name, last_name, date_of_birth, gender, email, phone, nationality,
   emergency_contact_name, emergency_contact_phone, department_id, academic_rank, highest_qualification, hire_date)
VALUES
  (1, 'F0001', 'Ama',   'Owusu',  '1980-03-14', 'Female', 'f0001@uarms.test', '0240000001', 'Ghanaian', 'Guardian 0001', '0241000001', 1, 'Senior Lecturer', 'PhD Computer Science', '2015-09-01'),
  (2, 'F0002', 'Kofi',  'Asante', '1976-11-02', 'Male',   'f0002@uarms.test', '0240000002', 'Ghanaian', 'Guardian 0002', '0241000002', 1, 'Lecturer',        'MSc Mathematics',      '2018-01-15');

INSERT IGNORE INTO students
  (student_id, student_number, first_name, last_name, date_of_birth, gender, email, phone, nationality,
   emergency_contact_name, emergency_contact_phone, programme_id, admission_date, previous_school, status)
VALUES
  (1, '202300001', 'Ama',    'Mensah',  '2004-05-20', 'Female', 's202300001@uarms.test', '0240000011', 'Ghanaian', 'Guardian 00001', '0241000011', 1, '2023-09-01', 'Achimota School',  'ACTIVE'),
  (2, '202400002', 'Kofi',   'Owusu',   '2005-01-08', 'Male',   's202400002@uarms.test', '0240000012', 'Ghanaian', 'Guardian 00002', '0241000012', 1, '2024-09-01', 'Prempeh College',  'ACTIVE'),
  (3, '202500003', 'Akosua', 'Asante',  '2006-07-30', 'Female', 's202500003@uarms.test', '0240000013', 'Ghanaian', 'Guardian 00003', '0241000013', 1, '2025-09-01', 'Mfantsipim School', 'ACTIVE'),
  (4, '202600004', 'Yaw',    'Boateng', '2006-12-12', 'Male',   's202600004@uarms.test', '0240000014', 'Ghanaian', 'Guardian 00004', '0241000014', 1, '2026-09-01', 'St. Louis Senior High', 'DEFERRED'),
  (5, '202200005', 'Abena',  'Addo',    '2003-02-25', 'Female', 's202200005@uarms.test', '0240000015', 'Ghanaian', 'Guardian 00005', '0241000015', 1, '2022-09-01', 'Wesley Girls High School', 'ACTIVE');

INSERT IGNORE INTO users (username, password_hash, role, faculty_id)
  SELECT LOWER(staff_number), @pw_hash, 'FACULTY', faculty_id FROM faculty WHERE faculty_id BETWEEN 1 AND 2;

INSERT IGNORE INTO users (username, password_hash, role, student_id)
  SELECT student_number, @pw_hash, 'STUDENT', student_id FROM students WHERE student_id BETWEEN 1 AND 5;

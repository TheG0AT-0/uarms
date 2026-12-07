-- =====================================================================
-- 05_scale_seed_a.sql  (Person A) - scale test data
--   faculty   1 - 200      (department_id 1 - 10)
--   students  1 - 10,000   (programme_id 1 - 20)
--   users     one per faculty and student
-- Run after 01-04 and after Person B's seed (departments 1-10 and
-- programmes 1-20 must exist). Safe to re-run (INSERT IGNORE).
--
-- student_number = <admission year 2022-2026><5-digit student_id>, e.g. 202300001
-- Every test login uses password  Test@1234
--   students: username = student_number     faculty: username = f0001 ...
-- All test users share one password hash (same salt); real accounts created
-- by the application get their own random salt.
-- =====================================================================
USE uarms_db;
SET SESSION cte_max_recursion_depth = 20000;
SET @pw_hash = 'sha256$0f1e2d3c4b5a6978$dd63989e6446caa6c58526d9de5167588ac16654304cf01dafe2968be463fa09';

-- ---- faculty 1-200 ----
INSERT IGNORE INTO faculty
  (faculty_id, staff_number, first_name, last_name, date_of_birth, gender, email, phone, address, nationality,
   emergency_contact_name, emergency_contact_phone, department_id, academic_rank, highest_qualification, hire_date)
WITH RECURSIVE seq (n) AS (SELECT 1 UNION ALL SELECT n + 1 FROM seq WHERE n < 200)
SELECT n,
  CONCAT('F', LPAD(n, 4, '0')),
  ELT(MOD(n, 12) + 1, 'Kwame','Ama','Kofi','Akosua','Yaw','Abena','Kwesi','Efua','Kojo','Adwoa','Nana','Esi'),
  ELT(MOD(n * 7, 12) + 1, 'Mensah','Owusu','Asante','Boateng','Addo','Appiah','Osei','Darko','Agyeman','Quaye','Tetteh','Amoah'),
  DATE_ADD('1965-01-01', INTERVAL MOD(n * 53, 7000) DAY),
  IF(MOD(n, 2) = 0, 'Male', 'Female'),
  CONCAT('f', LPAD(n, 4, '0'), '@uarms.test'),
  CONCAT('025', LPAD(n, 7, '0')),
  CONCAT('Staff Village ', n, ', Accra'),
  'Ghanaian',
  CONCAT('Guardian ', LPAD(n, 4, '0')),
  CONCAT('026', LPAD(n, 7, '0')),
  1 + MOD(n - 1, 10),
  ELT(MOD(n, 4) + 1, 'Lecturer', 'Senior Lecturer', 'Associate Professor', 'Professor'),
  ELT(MOD(n, 3) + 1, 'MSc', 'PhD', 'MPhil'),
  DATE_ADD('2008-01-01', INTERVAL MOD(n * 41, 5000) DAY)
FROM seq;

-- ---- students 1-10,000 ----
INSERT IGNORE INTO students
  (student_id, student_number, first_name, last_name, date_of_birth, gender, email, phone, address, nationality,
   emergency_contact_name, emergency_contact_phone, programme_id, admission_date, previous_school, status)
WITH RECURSIVE seq (n) AS (SELECT 1 UNION ALL SELECT n + 1 FROM seq WHERE n < 10000)
SELECT n,
  CONCAT(2022 + MOD(n, 5), LPAD(n, 5, '0')),
  ELT(MOD(n, 12) + 1, 'Kwame','Ama','Kofi','Akosua','Yaw','Abena','Kwesi','Efua','Kojo','Adwoa','Nana','Esi'),
  ELT(MOD(n DIV 12, 12) + 1, 'Mensah','Owusu','Asante','Boateng','Addo','Appiah','Osei','Darko','Agyeman','Quaye','Tetteh','Amoah'),
  DATE_ADD('2002-01-01', INTERVAL MOD(n * 37, 1500) DAY),
  IF(MOD(n, 2) = 0, 'Male', 'Female'),
  CONCAT('s', 2022 + MOD(n, 5), LPAD(n, 5, '0'), '@uarms.test'),
  CONCAT('024', LPAD(n, 7, '0')),
  CONCAT('House ', n, ', Accra'),
  'Ghanaian',
  CONCAT('Guardian ', LPAD(n, 5, '0')),
  CONCAT('020', LPAD(n, 7, '0')),
  1 + MOD(n - 1, 20),
  MAKEDATE(2022 + MOD(n, 5), 244),
  ELT(MOD(n, 6) + 1, 'Achimota School', 'Wesley Girls High School', 'Prempeh College', 'Mfantsipim School', 'St. Louis Senior High', 'Presbyterian Boys Secondary'),
  CASE WHEN MOD(n, 50) = 0 THEN 'WITHDRAWN' WHEN MOD(n, 97) = 0 THEN 'DEFERRED' ELSE 'ACTIVE' END
FROM seq;

-- ---- logins ----
INSERT IGNORE INTO users (username, password_hash, role, faculty_id)
  SELECT LOWER(staff_number), @pw_hash, 'FACULTY', faculty_id FROM faculty WHERE faculty_id BETWEEN 1 AND 200;

INSERT IGNORE INTO users (username, password_hash, role, student_id)
  SELECT student_number, @pw_hash, 'STUDENT', student_id FROM students WHERE student_id BETWEEN 1 AND 10000;

-- ---- quick check ----
SELECT (SELECT COUNT(*) FROM faculty)     AS faculty_rows,
       (SELECT COUNT(*) FROM students)    AS student_rows,
       (SELECT COUNT(*) FROM users)       AS user_rows;

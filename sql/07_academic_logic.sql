USE uarms_db;

-- Person B: course registration rules, enforced inside the database in one transaction.
-- Run after 01-04 and Person C's 05/06 files. Safe to re-run.
--
-- How this fits with Person C (do not change these without telling them):
--   * enrollments.status: B writes REGISTERED / DROPPED. C's sp_assign_grade sets COMPLETED and
--     sp_delete_grade sets REGISTERED again. A COMPLETED (graded) enrollment can never be dropped.
--   * "Passed" for prerequisites = a grade whose grade_scale.grade_point > 0 (same rule as C's
--     v_transcript / graduation list). Base tables are used, so C's views can change freely.
--   * course_offerings.faculty_id decides who may grade (C's rule); programme_courses.is_required
--     decides who may graduate (C's v_graduation_list).
--   * Error texts start with "UARMS: " so the C++ services can show them as friendly messages.
-- Rules: students register themselves, ADMIN may register anyone, FACULTY may not. Students need an
-- open registration window; ADMIN may register late. Max credits per semester: 18 (v_limit below).

DROP PROCEDURE IF EXISTS sp_register_student;
DELIMITER //
CREATE PROCEDURE sp_register_student(IN p_user_id INT, IN p_student_id INT,
                                     IN p_offering_id INT, IN p_on_date VARCHAR(10))
BEGIN
  DECLARE v_limit DECIMAL(4,1) DEFAULT 18.0;
  DECLARE v_role VARCHAR(10);
  DECLARE v_user_student INT;
  DECLARE v_student_active TINYINT;
  DECLARE v_on DATE;
  DECLARE v_course INT;
  DECLARE v_semester INT;
  DECLARE v_capacity INT;
  DECLARE v_offering_active TINYINT;
  DECLARE v_credits DECIMAL(3,1);
  DECLARE v_course_active TINYINT;
  DECLARE v_prereq INT;
  DECLARE v_open DATE;
  DECLARE v_close DATE;
  DECLARE v_taken INT;
  DECLARE v_current DECIMAL(6,1);
  DECLARE v_enrollment INT;
  DECLARE v_status VARCHAR(10);
  DECLARE v_passed INT;
  DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; RESIGNAL; END;

  SELECT role, student_id INTO v_role, v_user_student FROM users WHERE user_id = p_user_id AND is_active = 1;
  IF v_role IS NULL OR v_role = 'FACULTY' THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'UARMS: Not authorised to register students';
  END IF;
  IF v_role = 'STUDENT' AND (v_user_student IS NULL OR v_user_student <> p_student_id) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'UARMS: Students may only register themselves';
  END IF;

  IF p_on_date IS NULL OR p_on_date = '' THEN
    SET v_on = CURDATE();
  ELSE
    SET v_on = STR_TO_DATE(p_on_date, '%Y-%m-%d');
  END IF;
  IF v_on IS NULL THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'UARMS: Date must look like 2026-12-31';
  END IF;

  SELECT is_active INTO v_student_active FROM students WHERE student_id = p_student_id;
  IF v_student_active IS NULL THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'UARMS: Student not found';
  END IF;
  IF v_student_active = 0 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'UARMS: Student is not active';
  END IF;

  START TRANSACTION;
  -- Locking the offering row makes two students racing for the last seat take turns.
  SELECT o.course_id, o.semester_id, o.capacity, o.is_active, c.credits, c.is_active,
         c.prerequisite_id, s.registration_open, s.registration_close
    INTO v_course, v_semester, v_capacity, v_offering_active, v_credits, v_course_active,
         v_prereq, v_open, v_close
    FROM course_offerings o
    JOIN courses c   ON c.course_id = o.course_id
    JOIN semesters s ON s.semester_id = o.semester_id
   WHERE o.offering_id = p_offering_id
   FOR UPDATE;
  IF v_course IS NULL THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'UARMS: Course offering not found';
  END IF;
  IF v_offering_active = 0 OR v_course_active = 0 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'UARMS: This course is not open for registration';
  END IF;
  IF v_role = 'STUDENT' AND (v_open IS NULL OR v_close IS NULL OR v_on < v_open OR v_on > v_close) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'UARMS: Registration is closed for this semester';
  END IF;

  SELECT enrollment_id, status INTO v_enrollment, v_status
    FROM enrollments WHERE student_id = p_student_id AND offering_id = p_offering_id FOR UPDATE;
  IF v_enrollment IS NOT NULL AND v_status <> 'DROPPED' THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'UARMS: Already registered for this course';
  END IF;

  SELECT COUNT(*) INTO v_taken FROM enrollments WHERE offering_id = p_offering_id AND status <> 'DROPPED';
  IF v_taken >= v_capacity THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'UARMS: Course is full';
  END IF;

  IF v_prereq IS NOT NULL THEN
    SELECT COUNT(*) INTO v_passed
      FROM grades g
      JOIN enrollments e        ON e.enrollment_id = g.enrollment_id
      JOIN course_offerings po  ON po.offering_id = e.offering_id
      JOIN grade_scale gs       ON gs.letter_grade = g.letter_grade
     WHERE e.student_id = p_student_id AND po.course_id = v_prereq AND gs.grade_point > 0;
    IF v_passed = 0 THEN
      SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'UARMS: Prerequisite course not passed';
    END IF;
  END IF;

  SELECT COALESCE(SUM(c.credits), 0) INTO v_current
    FROM enrollments e
    JOIN course_offerings o ON o.offering_id = e.offering_id
    JOIN courses c          ON c.course_id = o.course_id
   WHERE e.student_id = p_student_id AND o.semester_id = v_semester AND e.status <> 'DROPPED';
  IF v_current + v_credits > v_limit THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'UARMS: Credit limit of 18 per semester would be exceeded';
  END IF;

  IF v_enrollment IS NULL THEN
    INSERT INTO enrollments (student_id, offering_id, status) VALUES (p_student_id, p_offering_id, 'REGISTERED');
  ELSE
    UPDATE enrollments SET status = 'REGISTERED', enrolled_at = NOW() WHERE enrollment_id = v_enrollment;
  END IF;
  INSERT INTO audit_log (user_id, action, details)
  VALUES (p_user_id, 'REGISTER', CONCAT('student ', p_student_id, ' offering ', p_offering_id));
  COMMIT;
END //
DELIMITER ;

-- Drop a registration. Students may drop their own while registration is open; ADMIN any time.
-- A graded (COMPLETED) enrollment can never be dropped.
DROP PROCEDURE IF EXISTS sp_drop_enrollment;
DELIMITER //
CREATE PROCEDURE sp_drop_enrollment(IN p_user_id INT, IN p_student_id INT,
                                    IN p_offering_id INT, IN p_on_date VARCHAR(10))
BEGIN
  DECLARE v_role VARCHAR(10);
  DECLARE v_user_student INT;
  DECLARE v_on DATE;
  DECLARE v_enrollment INT;
  DECLARE v_status VARCHAR(10);
  DECLARE v_open DATE;
  DECLARE v_close DATE;
  DECLARE v_graded INT;
  DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; RESIGNAL; END;

  SELECT role, student_id INTO v_role, v_user_student FROM users WHERE user_id = p_user_id AND is_active = 1;
  IF v_role IS NULL OR v_role = 'FACULTY' THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'UARMS: Not authorised to drop courses';
  END IF;
  IF v_role = 'STUDENT' AND (v_user_student IS NULL OR v_user_student <> p_student_id) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'UARMS: Students may only drop their own courses';
  END IF;

  IF p_on_date IS NULL OR p_on_date = '' THEN
    SET v_on = CURDATE();
  ELSE
    SET v_on = STR_TO_DATE(p_on_date, '%Y-%m-%d');
  END IF;
  IF v_on IS NULL THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'UARMS: Date must look like 2026-12-31';
  END IF;

  START TRANSACTION;
  SELECT e.enrollment_id, e.status, s.registration_open, s.registration_close
    INTO v_enrollment, v_status, v_open, v_close
    FROM enrollments e
    JOIN course_offerings o ON o.offering_id = e.offering_id
    JOIN semesters s        ON s.semester_id = o.semester_id
   WHERE e.student_id = p_student_id AND e.offering_id = p_offering_id
   FOR UPDATE;
  IF v_enrollment IS NULL THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'UARMS: No registration found for this course';
  END IF;
  IF v_status = 'DROPPED' THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'UARMS: This course is already dropped';
  END IF;
  SELECT COUNT(*) INTO v_graded FROM grades WHERE enrollment_id = v_enrollment;
  IF v_status = 'COMPLETED' OR v_graded > 0 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'UARMS: A graded course cannot be dropped';
  END IF;
  IF v_role = 'STUDENT' AND (v_open IS NULL OR v_close IS NULL OR v_on < v_open OR v_on > v_close) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'UARMS: Registration is closed, so the course cannot be dropped';
  END IF;

  UPDATE enrollments SET status = 'DROPPED' WHERE enrollment_id = v_enrollment;
  INSERT INTO audit_log (user_id, action, details)
  VALUES (p_user_id, 'DROP_COURSE', CONCAT('student ', p_student_id, ' offering ', p_offering_id));
  COMMIT;
END //
DELIMITER ;

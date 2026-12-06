USE uarms_db;

-- Person C: reporting views and the grade-assignment procedure. Safe to re-run.

-- Extra indexes for the 10,000-student case (grades are looked up by letter; payments by fee).
-- (grades.enrollment_id is already UNIQUE; fee_payments.student_id is already indexed.)
DROP PROCEDURE IF EXISTS sp_add_index_if_missing;
DELIMITER //
CREATE PROCEDURE sp_add_index_if_missing(IN t VARCHAR(64), IN idx VARCHAR(64), IN cols VARCHAR(200))
BEGIN
  IF NOT EXISTS (SELECT 1 FROM information_schema.statistics
                 WHERE table_schema = DATABASE() AND table_name = t AND index_name = idx) THEN
    SET @s = CONCAT('ALTER TABLE ', t, ' ADD INDEX ', idx, ' (', cols, ')');
    PREPARE st FROM @s; EXECUTE st; DEALLOCATE PREPARE st;
  END IF;
END //
DELIMITER ;
CALL sp_add_index_if_missing('fee_payments', 'idx_payments_fee', 'fee_id');
CALL sp_add_index_if_missing('grade_history', 'idx_history_grade', 'grade_id');
CALL sp_add_index_if_missing('enrollments', 'idx_enrollments_offering', 'offering_id');
DROP PROCEDURE sp_add_index_if_missing;

-- One row per graded course taken (dropped courses excluded). Used by transcripts and GPA.
CREATE OR REPLACE VIEW v_transcript AS
SELECT s.student_id, s.student_number,
       CONCAT_WS(' ', s.first_name, s.middle_name, s.last_name) AS student_name,
       s.programme_id, sem.semester_id, sem.name AS semester, sem.start_date,
       c.course_code, c.title, c.credits,
       g.score, g.letter_grade, gs.grade_point,
       (c.credits * gs.grade_point) AS quality_points
FROM grades g
JOIN enrollments e    ON e.enrollment_id = g.enrollment_id AND e.status <> 'DROPPED'
JOIN students s       ON s.student_id = e.student_id
JOIN course_offerings o ON o.offering_id = e.offering_id
JOIN courses c        ON c.course_id = o.course_id
JOIN semesters sem    ON sem.semester_id = o.semester_id
JOIN grade_scale gs   ON gs.letter_grade = g.letter_grade;

-- Cumulative GPA = SUM(credits * grade_point) / SUM(credits).
CREATE OR REPLACE VIEW v_student_gpa AS
SELECT student_id, student_number, student_name, programme_id,
       SUM(credits) AS credits_attempted,
       SUM(CASE WHEN grade_point > 0 THEN credits ELSE 0 END) AS credits_earned,
       ROUND(SUM(quality_points) / SUM(credits), 2) AS cgpa
FROM v_transcript
GROUP BY student_id, student_number, student_name, programme_id;

-- Per-semester GPA for transcript semester summaries.
CREATE OR REPLACE VIEW v_semester_gpa AS
SELECT student_id, semester_id, semester,
       SUM(credits) AS credits_attempted,
       ROUND(SUM(quality_points) / SUM(credits), 2) AS gpa
FROM v_transcript
GROUP BY student_id, semester_id, semester;

-- Graduating list: active students with cGPA >= lowest class boundary and every
-- required programme course passed (grade point > 0). Class comes from graduation_classes.
CREATE OR REPLACE VIEW v_graduation_list AS
SELECT v.student_id, v.student_number, v.student_name, p.name AS programme,
       v.credits_earned, v.cgpa, gc.name AS graduating_class
FROM v_student_gpa v
JOIN students st   ON st.student_id = v.student_id AND st.is_active = 1
JOIN programmes p  ON p.programme_id = v.programme_id
JOIN graduation_classes gc ON v.cgpa BETWEEN gc.min_gpa AND gc.max_gpa
WHERE NOT EXISTS (
  SELECT 1 FROM programme_courses pc
  WHERE pc.programme_id = v.programme_id AND pc.is_required = 1
    AND NOT EXISTS (
      SELECT 1 FROM v_transcript t
      WHERE t.student_id = v.student_id AND t.programme_id = v.programme_id
        AND t.grade_point > 0
        AND t.course_code = (SELECT course_code FROM courses WHERE course_id = pc.course_id)));

-- Fee position per student per fee item: amount due, paid, balance.
CREATE OR REPLACE VIEW v_fee_balance AS
SELECT s.student_id, s.student_number,
       CONCAT_WS(' ', s.first_name, s.last_name) AS student_name,
       f.fee_id, f.academic_year, f.amount AS amount_due,
       COALESCE(SUM(fp.amount), 0) AS amount_paid,
       f.amount - COALESCE(SUM(fp.amount), 0) AS balance
FROM students s
JOIN fee_structure f ON f.programme_id = s.programme_id
LEFT JOIN fee_payments fp ON fp.fee_id = f.fee_id AND fp.student_id = s.student_id
GROUP BY s.student_id, s.student_number, student_name, f.fee_id, f.academic_year, f.amount;

-- Assign or change a grade. Letter comes from grade_scale, history is logged, enrollment
-- marked COMPLETED, all in one transaction. Only the faculty member teaching the offering
-- (or an ADMIN) may grade. p_user_id is the logged-in users.user_id.
DROP PROCEDURE IF EXISTS sp_assign_grade;
DELIMITER //
CREATE PROCEDURE sp_assign_grade(IN p_enrollment_id INT, IN p_score DECIMAL(5,2),
                                 IN p_user_id INT, IN p_reason VARCHAR(255))
BEGIN
  DECLARE v_role VARCHAR(10);
  DECLARE v_user_faculty INT;
  DECLARE v_offering_faculty INT;
  DECLARE v_status VARCHAR(10);
  DECLARE v_letter VARCHAR(2);
  DECLARE v_grade_id INT;
  DECLARE v_old DECIMAL(5,2);

  DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; RESIGNAL; END;

  SELECT role, faculty_id INTO v_role, v_user_faculty FROM users WHERE user_id = p_user_id AND is_active = 1;
  IF v_role IS NULL OR v_role = 'STUDENT' THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Not authorised to assign grades';
  END IF;

  SELECT o.faculty_id, e.status INTO v_offering_faculty, v_status
  FROM enrollments e JOIN course_offerings o ON o.offering_id = e.offering_id
  WHERE e.enrollment_id = p_enrollment_id;
  IF v_status IS NULL THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Enrollment not found';
  END IF;
  IF v_status = 'DROPPED' THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Cannot grade a dropped enrollment';
  END IF;
  IF v_role = 'FACULTY' AND (v_user_faculty IS NULL OR v_user_faculty <> v_offering_faculty) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Faculty may only grade their own course offerings';
  END IF;

  SELECT letter_grade INTO v_letter FROM grade_scale WHERE p_score BETWEEN min_score AND max_score;
  IF v_letter IS NULL THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Score is outside the grade scale';
  END IF;

  START TRANSACTION;
  SELECT grade_id, score INTO v_grade_id, v_old FROM grades WHERE enrollment_id = p_enrollment_id FOR UPDATE;
  IF v_grade_id IS NULL THEN
    INSERT INTO grades (enrollment_id, score, letter_grade) VALUES (p_enrollment_id, p_score, v_letter);
    SET v_grade_id = LAST_INSERT_ID();
  ELSE
    UPDATE grades SET score = p_score, letter_grade = v_letter WHERE grade_id = v_grade_id;
  END IF;
  INSERT INTO grade_history (grade_id, old_score, new_score, changed_by_user_id, reason)
  VALUES (v_grade_id, v_old, p_score, p_user_id, p_reason);
  UPDATE enrollments SET status = 'COMPLETED' WHERE enrollment_id = p_enrollment_id;
  INSERT INTO audit_log (user_id, action, details)
  VALUES (p_user_id, 'ASSIGN_GRADE', CONCAT('enrollment ', p_enrollment_id, ' score ', p_score, ' ', v_letter));
  COMMIT;
END //
DELIMITER ;

-- Delete a grade (admin only): removes its history, reopens the enrollment, logs the action.
DROP PROCEDURE IF EXISTS sp_delete_grade;
DELIMITER //
CREATE PROCEDURE sp_delete_grade(IN p_enrollment_id INT, IN p_user_id INT)
BEGIN
  DECLARE v_role VARCHAR(10);
  DECLARE v_grade_id INT;
  DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; RESIGNAL; END;

  SELECT role INTO v_role FROM users WHERE user_id = p_user_id AND is_active = 1;
  IF v_role IS NULL OR v_role <> 'ADMIN' THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Only an administrator may delete grades';
  END IF;
  SELECT grade_id INTO v_grade_id FROM grades WHERE enrollment_id = p_enrollment_id;
  IF v_grade_id IS NULL THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'No grade exists for this enrollment';
  END IF;

  START TRANSACTION;
  DELETE FROM grade_history WHERE grade_id = v_grade_id;
  DELETE FROM grades WHERE grade_id = v_grade_id;
  UPDATE enrollments SET status = 'REGISTERED' WHERE enrollment_id = p_enrollment_id;
  INSERT INTO audit_log (user_id, action, details)
  VALUES (p_user_id, 'DELETE_GRADE', CONCAT('enrollment ', p_enrollment_id));
  COMMIT;
END //
DELIMITER ;

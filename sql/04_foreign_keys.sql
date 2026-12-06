USE uarms_db;

-- Links between different people's tables. Run once, after 01, 02 and 03.
ALTER TABLE students ADD CONSTRAINT fk_students_programme FOREIGN KEY (programme_id) REFERENCES programmes(programme_id) ON DELETE RESTRICT;
ALTER TABLE faculty ADD CONSTRAINT fk_faculty_department FOREIGN KEY (department_id) REFERENCES departments(department_id) ON DELETE RESTRICT;
ALTER TABLE course_offerings ADD CONSTRAINT fk_course_offerings_faculty FOREIGN KEY (faculty_id) REFERENCES faculty(faculty_id) ON DELETE RESTRICT;
ALTER TABLE enrollments ADD CONSTRAINT fk_enrollments_student FOREIGN KEY (student_id) REFERENCES students(student_id) ON DELETE RESTRICT;
ALTER TABLE grades ADD CONSTRAINT fk_grades_enrollment FOREIGN KEY (enrollment_id) REFERENCES enrollments(enrollment_id) ON DELETE RESTRICT;
ALTER TABLE grade_history ADD CONSTRAINT fk_grade_history_changed_by_user FOREIGN KEY (changed_by_user_id) REFERENCES users(user_id) ON DELETE RESTRICT;
ALTER TABLE fee_payments ADD CONSTRAINT fk_fee_payments_student FOREIGN KEY (student_id) REFERENCES students(student_id) ON DELETE RESTRICT;
ALTER TABLE fee_structure ADD CONSTRAINT fk_fee_structure_programme FOREIGN KEY (programme_id) REFERENCES programmes(programme_id) ON DELETE RESTRICT;

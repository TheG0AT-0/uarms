-- =====================================================================
-- 01_people.sql  (Person A: People and Access)
-- Tables: students, faculty, admin_staff, users, audit_log
-- Needs MySQL 8.0.16+ (CHECK constraints are enforced from that version).
--
-- Password format stored in users.password_hash (agreed contract):
--     sha256$<saltHex>$<digestHex>
-- where digestHex = lowercase hex of SHA-256( saltHex + password )
-- (saltHex is the salt as text, concatenated in front of the password).
--
-- Foreign keys to Person B's tables (students.programme_id,
-- faculty.department_id) are NOT created here; see 04_foreign_keys.sql.
-- =====================================================================
CREATE DATABASE IF NOT EXISTS uarms_db CHARACTER SET utf8mb4;
USE uarms_db;

CREATE TABLE IF NOT EXISTS students (
  student_id INT AUTO_INCREMENT PRIMARY KEY,
  student_number VARCHAR(20) NOT NULL UNIQUE,
  first_name VARCHAR(50) NOT NULL,
  middle_name VARCHAR(50),
  last_name VARCHAR(50) NOT NULL,
  date_of_birth DATE,
  gender VARCHAR(10),
  email VARCHAR(100) NOT NULL UNIQUE,
  phone VARCHAR(20),
  address VARCHAR(255),
  nationality VARCHAR(60),
  emergency_contact_name VARCHAR(100),
  emergency_contact_phone VARCHAR(20),
  programme_id INT,
  admission_date DATE,
  previous_school VARCHAR(150),
  status ENUM('ACTIVE','DEFERRED','WITHDRAWN','GRADUATED') NOT NULL DEFAULT 'ACTIVE',
  is_active TINYINT(1) NOT NULL DEFAULT 1,
  INDEX idx_students_name (last_name, first_name),
  INDEX idx_students_programme (programme_id),
  INDEX idx_students_status (status),
  created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
  updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS faculty (
  faculty_id INT AUTO_INCREMENT PRIMARY KEY,
  staff_number VARCHAR(20) NOT NULL UNIQUE,
  first_name VARCHAR(50) NOT NULL,
  middle_name VARCHAR(50),
  last_name VARCHAR(50) NOT NULL,
  date_of_birth DATE,
  gender VARCHAR(10),
  email VARCHAR(100) NOT NULL UNIQUE,
  phone VARCHAR(20),
  address VARCHAR(255),
  nationality VARCHAR(60),
  emergency_contact_name VARCHAR(100),
  emergency_contact_phone VARCHAR(20),
  department_id INT,
  academic_rank VARCHAR(50),
  highest_qualification VARCHAR(100),
  hire_date DATE,
  is_active TINYINT(1) NOT NULL DEFAULT 1,
  INDEX idx_faculty_name (last_name, first_name),
  INDEX idx_faculty_department (department_id),
  created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
  updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS admin_staff (
  admin_id INT AUTO_INCREMENT PRIMARY KEY,
  staff_number VARCHAR(20) NOT NULL UNIQUE,
  first_name VARCHAR(50) NOT NULL,
  middle_name VARCHAR(50),
  last_name VARCHAR(50) NOT NULL,
  date_of_birth DATE,
  gender VARCHAR(10),
  email VARCHAR(100) NOT NULL UNIQUE,
  phone VARCHAR(20),
  address VARCHAR(255),
  nationality VARCHAR(60),
  emergency_contact_name VARCHAR(100),
  emergency_contact_phone VARCHAR(20),
  job_title VARCHAR(80),
  office VARCHAR(80),
  hire_date DATE,
  is_active TINYINT(1) NOT NULL DEFAULT 1,
  INDEX idx_admin_staff_name (last_name, first_name),
  created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
  updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- One login per person. Exactly one of student_id / faculty_id / admin_id is
-- filled, and it must match role. Modules receive that person's ID
-- (student_id for STUDENT, faculty_id for FACULTY), never user_id.
CREATE TABLE IF NOT EXISTS users (
  user_id INT AUTO_INCREMENT PRIMARY KEY,
  username VARCHAR(50) NOT NULL UNIQUE,
  password_hash VARCHAR(255) NOT NULL,
  role ENUM('ADMIN','FACULTY','STUDENT') NOT NULL,
  student_id INT UNIQUE,
  faculty_id INT UNIQUE,
  admin_id INT UNIQUE,
  failed_attempts INT NOT NULL DEFAULT 0,
  locked_until DATETIME NULL,
  last_login DATETIME NULL,
  is_active TINYINT(1) NOT NULL DEFAULT 1,
  CONSTRAINT fk_users_student FOREIGN KEY (student_id) REFERENCES students(student_id) ON DELETE RESTRICT,
  CONSTRAINT fk_users_faculty FOREIGN KEY (faculty_id) REFERENCES faculty(faculty_id) ON DELETE RESTRICT,
  CONSTRAINT fk_users_admin FOREIGN KEY (admin_id) REFERENCES admin_staff(admin_id) ON DELETE RESTRICT,
  CONSTRAINT chk_users_role_link CHECK (
    (role = 'STUDENT' AND student_id IS NOT NULL AND faculty_id IS NULL AND admin_id IS NULL) OR
    (role = 'FACULTY' AND faculty_id IS NOT NULL AND student_id IS NULL AND admin_id IS NULL) OR
    (role = 'ADMIN'   AND admin_id   IS NOT NULL AND student_id IS NULL AND faculty_id IS NULL)),
  created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
  updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- user_id is NULL for a failed login with an unknown username
-- (put the attempted username in details).
CREATE TABLE IF NOT EXISTS audit_log (
  audit_id INT AUTO_INCREMENT PRIMARY KEY,
  user_id INT NULL,
  action VARCHAR(100) NOT NULL,
  entity_type VARCHAR(50),
  entity_id INT,
  details VARCHAR(500),
  INDEX idx_audit_log_entity (entity_type, entity_id),
  INDEX idx_audit_log_created (created_at),
  CONSTRAINT fk_audit_log_user FOREIGN KEY (user_id) REFERENCES users(user_id) ON DELETE RESTRICT,
  created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
  updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- =====================================================================
-- 07_default_admin.sql (Person A) - the one login the system needs to start.
-- Run once on the REAL database after 01-04, in any order relative to the other
-- seeds (it does not depend on fixed ids). Do not run it on a test database
-- loaded with C's fixture, because that fixture creates its own admin user.
-- Username: admin   Password: Admin@123   (change it after first login)
-- Safe to re-run (INSERT IGNORE on the unique staff number and username).
-- =====================================================================
USE uarms_db;

INSERT IGNORE INTO admin_staff (staff_number, first_name, last_name, email, job_title, office)
VALUES ('A0001', 'System', 'Administrator', 'admin@uarms.test', 'Registrar', 'Registry Office');

INSERT IGNORE INTO users (username, password_hash, role, admin_id)
SELECT 'admin', 'sha256$a1b2c3d4e5f60718$9625a6c207ba950ac83bbd856c466408c021a28e296a970ece60f1fe2244742e', 'ADMIN', admin_id
FROM admin_staff WHERE staff_number = 'A0001';

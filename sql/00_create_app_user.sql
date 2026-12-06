-- Shared by the whole team: the application login (the team rule is "never log in as root").
-- Run ONCE as root in Workbench/phpMyAdmin, AFTER 01-04 (so uarms_db exists). Change the password
-- and keep it in your local uarms_db.config, never in GitHub.
CREATE USER IF NOT EXISTS 'uarms_app'@'localhost' IDENTIFIED BY 'ChangeMe_123';
GRANT SELECT, INSERT, UPDATE, DELETE, EXECUTE ON uarms_db.* TO 'uarms_app'@'localhost';
FLUSH PRIVILEGES;

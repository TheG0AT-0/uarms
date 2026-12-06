USE uarms_db;

-- Person C: graduation class boundaries (cumulative GPA, 2 decimals). Below 2.00 = does not qualify.
INSERT INTO graduation_classes (name, min_gpa, max_gpa) VALUES
  ('First Class',        3.60, 4.00),
  ('Second Class Upper', 3.00, 3.59),
  ('Second Class Lower', 2.50, 2.99),
  ('Third Class',        2.00, 2.49)
ON DUPLICATE KEY UPDATE min_gpa = VALUES(min_gpa), max_gpa = VALUES(max_gpa);

USE uarms_db;

-- Person C: grade scale seed. Standard 4.0 scale. Change values here only.
-- Scores have 2 decimals, so ranges end at .99 and a plain BETWEEN lookup finds exactly one row.
INSERT INTO grade_scale (letter_grade, min_score, max_score, grade_point) VALUES
  ('A',  80.00, 100.00, 4.00),
  ('B+', 75.00,  79.99, 3.50),
  ('B',  70.00,  74.99, 3.00),
  ('C+', 65.00,  69.99, 2.50),
  ('C',  60.00,  64.99, 2.00),
  ('D+', 55.00,  59.99, 1.50),
  ('D',  50.00,  54.99, 1.00),
  ('F',   0.00,  49.99, 0.00)
ON DUPLICATE KEY UPDATE
  min_score = VALUES(min_score), max_score = VALUES(max_score), grade_point = VALUES(grade_point);

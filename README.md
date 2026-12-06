# UARMS - University Academic Record Management System (CS313)

Team project: C++/CLI Windows Forms + MySQL (`uarms_db`).

| Person | Area | Folder |
|---|---|---|
| A | People: login, main menu, students, faculty, admin staff | `cpp/PersonA` |
| B | Academics: departments, programmes, courses, registration | `cpp/PersonB` |
| C | Results and fees: grading, fees, reports, transcripts | `cpp/PersonC` |
| All | Shared database class and exceptions | `cpp/Common` |

## Database
Run in order: `sql/01_people.sql`, `02_academic.sql`, `03_assessment_fees.sql`, `04_foreign_keys.sql`,
`05_scale_seed_grades.sql`, `05_scale_seed_graduation.sql`, `06_results_fees_logic.sql`, then
`00_create_app_user.sql` once. Never commit database passwords (`uarms_db.config` is git-ignored).

## Team rules
One branch per person (`person-a`, `person-b`, `person-c`). Commit often. Do not edit another person's folder
without telling them. Shared-class setup: see `cpp/Common/README_SharedDatabase.md`.

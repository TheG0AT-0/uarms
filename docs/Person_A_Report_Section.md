# Module 1: People and Access (Person A) - challenges and solutions

This section is written to be pasted into the group project report. It covers the two challenges owned by this module, **security** and **user roles**, and the other problems met while building it.

## 1. Security: preventing unauthorised access

| Risk | What the module does |
|---|---|
| Stolen or guessed passwords | Passwords are never stored in plain text. Each is stored as `sha256$<salt>$<digest>`, where the salt is a fresh random 16-character value, so two users with the same password have different hashes. Passwords are compared in constant time and are never written to the audit log or the screen (they are typed without echo). |
| Guessing attacks | After 5 wrong passwords the account is locked for 15 minutes, even if the right password is typed during the lock. The messages for "unknown user" and "wrong password" are identical, so the screen does not reveal which usernames exist. |
| SQL injection | Every query goes through `DatabaseManager::prepare()` with `?` placeholders. No SQL is built by joining user input. The only text added to a statement is fixed column names chosen by the program. |
| Over-powerful database account | The application connects as `uarms_app`, which has only the privileges the system needs (select, insert, update, delete, and execute for stored procedures) on `uarms_db`. It cannot drop or create tables, and it is not `root`. The database password is read from an environment variable, not from the source code. |
| Accounts of people who have left | Removing a person is a soft delete: the record stays (so grades and fees still refer to it) and the login is disabled. Resetting a password does not re-enable a removed account. |
| No trace of who did what | Logins (successful and failed), account locks, and every create, update and delete of a people record are written to `audit_log` with the user, the action, the record and the time. |

## 2. User roles: controlling access to data

- Three roles, stored exactly as `ADMIN`, `FACULTY`, `STUDENT`.
- The role comes from the account, not from anything the user types. After login the router in `main.cpp` opens the menu for that role only, and there is no route from one role's menu to another's.
- **Admin** manages people records, resets passwords and reads the audit log. **Faculty** and **students** can only see and edit their own profile (contact details and password).
- The "my account" screen always loads the person linked to the logged-in account, so a user cannot open another person's record by typing an ID.
- Modules owned by Persons B and C receive only the person's own id (`student_id` or `faculty_id`), so their queries can be limited to that person's data (for example, faculty only see grades for offerings they teach).
- The database backs this up: each login points to exactly one student, faculty or admin record, and a `CHECK` constraint rejects an account whose role does not match the record it points to.

## 3. Other challenges faced and how they were solved

| Challenge | Solution |
|---|---|
| The student number contains the database-generated id, which does not exist until the row is inserted. | Insert with a throw-away unique value, read the new id, then update the number (admission year + 5-digit id) inside one transaction. |
| Capturing a person must create the record and login together; repositories also start their own transactions. | The record and login are saved in one transaction (with a depth counter so nested calls only commit at the outermost boundary and roll back on failure); an audit logging failure shows a warning but does not undo the save. |
| A failed login with an unknown username has no user to point to in the audit log. | `audit_log.user_id` allows NULL and the attempted name is stored in the details. |
| A person who has records elsewhere (grades, fees, enrollments) cannot be hard-deleted without breaking integrity. | Foreign keys use `ON DELETE RESTRICT` and the application only soft-deletes. |
| Testing found that resetting the password of a removed person switched the account back on. | The reset now only updates active accounts, and an automated test checks it. |
| Testing also found that the default admin could be missing if the large seed ran first, because it asked for a fixed user id. | The admin seed no longer depends on ids and is safe to run in any order, and more than once. |
| Searching 10,000+ students must stay fast. | Indexes on names, the student number, the programme and the status; the unique indexes on number and email; searches are prefix matches, paginated at 20 rows, with a separate count query. The query plan uses the indexes. Tested with 10,000 students and 10,200 login accounts. |

## 4. Known limitations (stated honestly)

- Passwords use one round of salted SHA-256. This is adequate for the project but a slow function such as bcrypt or PBKDF2 would be stronger in a real system.
- New accounts get a random temporary password; the system does not force a change at the first login.
- Removed people cannot be restored from the screens (the data is kept in the database).
- Faculty can be searched by department id but not by department name, to keep this module independent of Person B's tables.

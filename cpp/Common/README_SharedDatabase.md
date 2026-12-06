# Shared database class (MySqlDatabase) - for ALL three people

Files (put them in the common folder): IDatabase.h, UarmsException.h, MySqlDatabase.h, MySqlDatabase.cpp

## One-time setup (each person, on their own computer)
1. Build the database: run 01, 02, 03, 04, then the 05 files and 06 (Person C) in Workbench/phpMyAdmin.
2. Run sql/00_create_app_user.sql once (creates the `uarms_app` login so nobody uses root).
3. Visual Studio project: add reference to MySql.Data (same one the AshesiMIS lab used:
   Project > Add Reference > Browse > MySql.Data.dll). Set MySqlDatabase.cpp to compile with /clr
   (the CLR project you already use does this). Add the Common folder to
   Properties > C/C++ > General > Additional Include Directories.
4. Copy uarms_db.config.example to uarms_db.config next to the built .exe and put your password in it.

## Using it (any module)
    MySqlDatabase db = MySqlDatabase::fromConfigFile("uarms_db.config");   // once, at startup
    auto rows = db.query("SELECT first_name FROM students WHERE student_id = ?", {"5"});
    db.execute("UPDATE students SET phone = ? WHERE student_id = ?", {"024...", "5"});
    // values go in the {} list, NEVER pasted into the SQL text

## Rules (from the meeting guide)
Prepared statements only (this class forces it), no root login, one shared connection object passed by
reference to the services (e.g. GradeService grades(db);).

## If the connection fails with an SSL message
Add `SslMode=none;` to the connection string in MySqlDatabase.cpp (older XAMPP servers have no SSL).

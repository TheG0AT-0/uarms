# Person C forms: Visual Studio 2022 setup

Put the 3 code files in the repo at `cpp/PersonC/Forms/` (FormUtil.h, MainForm.h, main.cpp).

## 1. One-time Visual Studio check
Visual Studio Installer > Modify > make sure these are ticked:
- Workload: **Desktop development with C++**
- Individual components: **C++/CLI support for v143 build tools (Latest)** and **.NET Framework 4.8 targeting pack**

## 2. Create the project
1. Create a new project > search **CLR Empty Project** > pick the **.NET Framework** one.
2. Name it `UarmsPersonC`. Location: inside your repo folder (`uarms-repo-starter`).
3. In Solution Explorer: right-click the project > Add > **Existing Item** and add (select all, Add):
   - every `.h` and `.cpp` in `cpp/Common` (not the README or .config.example)
   - every `.h` and `.cpp` in `cpp/PersonC` (not README.md)
   - the 3 files in `cpp/PersonC/Forms`

## 3. Project Properties (Configuration: All Configurations)
| Setting | Value |
|---|---|
| Advanced > Common Language Runtime Support | Common Language Runtime Support (/clr) |
| C/C++ > Precompiled Headers | Not Using Precompiled Headers |
| C/C++ > Language > C++ Language Standard | ISO C++17 |
| C/C++ > Code Generation > Enable C++ Exceptions | Yes with SEH Exceptions (/EHa) |
| Linker > System > SubSystem | Windows (/SUBSYSTEM:WINDOWS) |
| Linker > Advanced > Entry Point | main |

## 4. Add MySql.Data (same DLL as the AshesiMIS lab)
Project > Add > Reference > Browse > select `MySql.Data.dll`.
In Solution Explorer open References, click MySql.Data, and make sure **Copy Local = True**.

## 5. Config file
Copy `uarms_db.config` into the folder that holds the built `.exe` (look in `x64\Debug` or `Debug`):
```
host=localhost
port=3306
database=uarms_db
user=root
password=
```

## 6. Build and run
Build > Rebuild Solution. If errors appear, copy the first 5 lines of the Error List to me.
If the app starts and the top bar says **Connected to uarms_db** with users in the drop-down, the shared class works.
- SSL error on connect: add `SslMode=none;` to the connection string in `MySqlDatabase.cpp`.
- "Could not load file or assembly" at start: copy every `.dll` from the MySql.Data folder next to the `.exe`.

## 7. Test script (uses the fixture data)
1. Sign in as **esi (FACULTY)** > Grade entry > Offering ID `1` > Load. Select Efua, score `64`, Save. The letter appears.
2. Still as esi, load Offering ID `3`. It must be refused (Yaw's course).
3. Sign in as **admin** > Transcript > student `1` > Show. Ama should have CGPA 3.43. Try Save to file.
4. Fees > student `1` > Show. Record payment: Fee ID `1`, amount `400`, reference `R-001`. The balance becomes 600.
5. Record `700` more. It must be refused (exceeds balance).
6. Sign in as **ama (STUDENT)** > Transcript > student `2`. It must be refused.
7. Admin > Graduating list > Load list.

## 8. Add to .gitignore before you commit
```
.vs/
x64/
Debug/
Release/
*.user
```

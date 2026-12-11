# CUB University Management System (CUB_UMS_Local)

# Note on language statistics: The whole project is written in C (100%). GitHub may show a small percentage of C++ only because the CivetWeb library's .inl files (plain C) are labelled as C++ by their file extension.

A fully offline University Management System written in C. It runs a local
embedded web server (CivetWeb), stores data in a binary file, and uses no
internet links or external libraries at runtime.

**Student:** Group Project 
**Instructor:** (instructor name)
## Features
- Admin and student login
- Add, view, edit, delete students (full CRUD)
- Search by name, ID or department
- CGPA calculator using the 4.00 grading scale
- Input validation (duplicate IDs, empty fields, valid ranges)
- Persistent storage in a local binary file (`data/students.dat`)
- Student accounts can only see their own record

## Technologies
- C (GCC)
- CivetWeb embedded web server
- HTML, CSS, JavaScript (no frameworks, no CDN links)

## Project structure
```
CUB_UMS_Local/
├── lib/        civetweb.c / civetweb.h  (embedded server)
├── src/
│   ├── main.c        server startup and API routes
│   ├── auth.c/.h     login logic
│   ├── student.c/.h  binary file CRUD operations
│   └── academic.c/.h CGPA and grade point calculation
├── web/
│   ├── index.html    login page
│   ├── students.html student management and CGPA calculator
│   └── assets/       style.css, app.js, logo.png
├── data/       students.dat (binary database, created automatically)
└── build/      compiled executable
```

## How to build and run

**Linux / Codespaces**
```
gcc src/*.c lib/civetweb.c -Ilib -Isrc -DNO_SSL -o build/cub_ums -lpthread -ldl -lm
./build/cub_ums
```

**Windows (MinGW)**
```
gcc src/*.c lib/civetweb.c -Ilib -Isrc -DNO_SSL -o build/cub_ums.exe -lws2_32
build\cub_ums.exe
```

Then open `http://localhost:8080` in a browser. Run the program from the
project root folder so the `web/` and `data/` paths resolve.

## Login details
| Role | Username | Password |
|------|----------|----------|
| Admin | admin | admin123 |
| Student | student ID | student ID |

## How it works
1. The browser loads the HTML pages from the `web/` folder.
2. JavaScript calls the C server through API routes:
   `/api/login`, `/api/students`, `/api/student_update`,
   `/api/student_delete`, `/api/cgpa`.
3. The C code reads and writes fixed-size `Student` records in
   `data/students.dat` using `fread` / `fwrite`.
4. Deleting a student marks the record inactive instead of shifting the file.

## Grading scale
80+ = 4.00, 75 = 3.75, 70 = 3.50, 65 = 3.25, 60 = 3.00, 55 = 2.75,
50 = 2.50, 45 = 2.25, 40 = 2.00, below 40 = 0.00.
CGPA = sum(grade point x credit) / sum(credit).

## Limitations and future work
- Passwords are hardcoded or ID-based (no hashing or sessions)
- No teacher, course registration or attendance modules
- Single-user file access (no locking)

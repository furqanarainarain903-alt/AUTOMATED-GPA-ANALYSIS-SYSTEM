# Automated GPA & Performance Analytics System

Console-based GPA and performance analytics system written in C.

## Build

```sh
make
```

## Run

```sh
./gpa_system
```

## Default Admin Login

- Username: `admin`
- Password: `admin123`

The program creates these data files automatically on first run:

- `admins.dat`
- `instructors.dat`
- `students.dat`
- `complaints.dat`

To clear all saved records and start fresh:

```sh
make reset-data
```

## Features

- Admin login with instructor and student add/delete/view/search/edit management.
- Instructor login with student management and complaint resolution.
- Student signup/login.
- Student GPA, CGPA, transcript, teacher remarks, class ranking, and complaint submission.
- Complaint-based marks update flow that immediately affects the student transcript and GPA.
- Persistent records through binary file handling.

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ADMIN_FILE      "admins.dat"
#define INSTRUCTOR_FILE "instructors.dat"
#define STUDENT_FILE    "students.dat"
#define COMPLAINT_FILE  "complaints.dat"

#define MAX_RECORDS  500
#define MAX_COURSES  8
#define MAX_NAME     64
#define MAX_USERNAME 32
#define MAX_PASSWORD 32
#define MAX_DEPT     48
#define MAX_PROGRAM  48
#define MAX_CODE     16
#define MAX_TITLE    64
#define MAX_REMARK   160
#define MAX_MESSAGE  240
#define MAX_STATUS   16

/* ── Structs ─────────────────────────────────────────────────────────── */

typedef struct {
    char username[MAX_USERNAME];
    char password[MAX_PASSWORD];
} Admin;

typedef struct {
    int  id;
    char name[MAX_NAME];
    char department[MAX_DEPT];
    char username[MAX_USERNAME];
    char password[MAX_PASSWORD];
} Instructor;

typedef struct {
    char  code[MAX_CODE];
    char  title[MAX_TITLE];
    int   credits;
    float marks;
    int   instructorId;
} Course;

typedef struct {
    int    id;
    char   name[MAX_NAME];
    char   username[MAX_USERNAME];
    char   password[MAX_PASSWORD];
    char   program[MAX_PROGRAM];
    int    semester;
    int    courseCount;
    Course courses[MAX_COURSES];
    char   remarks[MAX_REMARK];
} Student;

typedef struct {
    int  id;
    int  studentId;
    int  instructorId;
    char courseCode[MAX_CODE];
    char message[MAX_MESSAGE];
    char status[MAX_STATUS];
} Complaint;

/* ── Forward declarations ────────────────────────────────────────────── */

static void ensureDataFiles(void);
static void mainMenu(void);
static void adminLogin(void);
static void instructorLogin(void);
static void studentLogin(void);
static void studentSignup(void);

static int loadAdmins      (Admin       admins[],       int max);
static int loadInstructors (Instructor  instructors[],  int max);
static int loadStudents    (Student     students[],     int max);
static int loadComplaints  (Complaint   complaints[],   int max);
static int saveInstructors (Instructor  instructors[],  int count);
static int saveStudents    (Student     students[],     int count);
static int saveComplaints  (Complaint   complaints[],   int count);

static void adminMenu(void);
static void instructorMenu(Instructor instructor);
static void studentMenu(Student student);
static void manageInstructors(void);
static void manageStudents(int actorInstructorId);
static void instructorComplaintMenu(Instructor instructor);

static void addInstructor(void);
static void deleteInstructor(void);
static void viewInstructors(void);
static void searchInstructor(void);
static void editInstructor(void);

static void addStudent(int actorInstructorId);
static void deleteStudent(void);
static void viewStudents(void);
static void searchStudent(void);
static void editStudent(int actorInstructorId);

static void displayStudentSummary   (Student student);
static void displayStudentTranscript(Student student);
static void displayStudentRanking   (int studentId);
static void displayStudentComplaints(int studentId);
static void submitComplaint         (Student student);

static int         findInstructorById      (Instructor instructors[], int count, int id);
static int         findInstructorByUsername(Instructor instructors[], int count, const char *username);
static int         findStudentById         (Student    students[],    int count, int id);
static int         findStudentByUsername   (Student    students[],    int count, const char *username);
static int         findCourseByCode        (Student *student, const char *code);
static int         nextComplaintId         (void);
static int         usernameExists          (const char *username);
static float       gradePoint              (float marks);
static const char *gradeLetter             (float marks);
static float       calculateGPA            (Student student);
static int         containsIgnoreCase      (const char *text, const char *key);

static void  readLine      (const char *prompt, char *buffer, int size);
static int   readInt       (const char *prompt, int min, int max);
static float readFloat     (const char *prompt, float min, float max);
static void  trimNewline   (char *text);
static void  copyIfNotBlank(const char *prompt, char *field, int size);
static void  selectProgram (char *field, int size);
static void  printSeparator(void);

/* ── Entry point ─────────────────────────────────────────────────────── */

int main(void) {
    ensureDataFiles();
    mainMenu();
    return 0;
}

/* ── File initialisation ─────────────────────────────────────────────── */

static void ensureDataFiles(void) {
    FILE *file = fopen(ADMIN_FILE, "rb");
    if (file == NULL) {
        Admin admin;
        memset(&admin, 0, sizeof(Admin));
        strncpy(admin.username, "admin",    sizeof(admin.username)  - 1);
        strncpy(admin.password, "admin123", sizeof(admin.password)  - 1);
        file = fopen(ADMIN_FILE, "wb");
        if (file != NULL) {
            fwrite(&admin, sizeof(Admin), 1, file);
            fclose(file);
        }
    } else {
        fclose(file);
    }
    file = fopen(INSTRUCTOR_FILE, "ab"); if (file) fclose(file);
    file = fopen(STUDENT_FILE,    "ab"); if (file) fclose(file);
    file = fopen(COMPLAINT_FILE,  "ab"); if (file) fclose(file);
}

/* ── Load / save ─────────────────────────────────────────────────────── */

static int loadAdmins(Admin admins[], int max) {
    FILE *file = fopen(ADMIN_FILE, "rb");
    int count = 0;
    if (!file) return 0;
    while (count < max && fread(&admins[count], sizeof(Admin), 1, file) == 1) count++;
    fclose(file);
    return count;
}

static int loadInstructors(Instructor instructors[], int max) {
    FILE *file = fopen(INSTRUCTOR_FILE, "rb");
    int count = 0;
    if (!file) return 0;
    while (count < max && fread(&instructors[count], sizeof(Instructor), 1, file) == 1) count++;
    fclose(file);
    return count;
}

static int loadStudents(Student students[], int max) {
    FILE *file = fopen(STUDENT_FILE, "rb");
    int count = 0;
    if (!file) return 0;
    while (count < max && fread(&students[count], sizeof(Student), 1, file) == 1) count++;
    fclose(file);
    return count;
}

static int loadComplaints(Complaint complaints[], int max) {
    FILE *file = fopen(COMPLAINT_FILE, "rb");
    int count = 0;
    if (!file) return 0;
    while (count < max && fread(&complaints[count], sizeof(Complaint), 1, file) == 1) count++;
    fclose(file);
    return count;
}

static int saveInstructors(Instructor instructors[], int count) {
    FILE *file = fopen(INSTRUCTOR_FILE, "wb");
    if (!file) { printf("Error: unable to save instructors.\n"); return 0; }
    fwrite(instructors, sizeof(Instructor), count, file);
    fclose(file);
    return 1;
}

static int saveStudents(Student students[], int count) {
    FILE *file = fopen(STUDENT_FILE, "wb");
    if (!file) { printf("Error: unable to save students.\n"); return 0; }
    fwrite(students, sizeof(Student), count, file);
    fclose(file);
    return 1;
}

static int saveComplaints(Complaint complaints[], int count) {
    FILE *file = fopen(COMPLAINT_FILE, "wb");
    if (!file) { printf("Error: unable to save complaints.\n"); return 0; }
    fwrite(complaints, sizeof(Complaint), count, file);
    fclose(file);
    return 1;
}

/* ── Main menu ───────────────────────────────────────────────────────── */

static void mainMenu(void) {
    int choice;
    do {
        printSeparator();
        printf("  Automated GPA & Performance Analytics System\n");
        printSeparator();
        printf("  1. Admin Login\n");
        printf("  2. Instructor Login\n");
        printf("  3. Student Login\n");
        printf("  4. Student Sign Up\n");
        printf("  5. Exit\n");
        printSeparator();
        choice = readInt("Choose an option: ", 1, 5);
        switch (choice) {
            case 1: adminLogin();    break;
            case 2: instructorLogin(); break;
            case 3: studentLogin();  break;
            case 4: studentSignup(); break;
            case 5: printf("\nGoodbye!\n\n"); break;
        }
    } while (choice != 5);
}

/* ── Login functions ─────────────────────────────────────────────────── */

static void adminLogin(void) {
    Admin admins[MAX_RECORDS];
    char  username[MAX_USERNAME];
    char  password[MAX_PASSWORD];
    int   count = loadAdmins(admins, MAX_RECORDS);
    int   i;

    printf("\n--- Admin Login ---\n");
    readLine("Username: ", username, sizeof(username));
    readLine("Password: ", password, sizeof(password));

    for (i = 0; i < count; i++) {
        if (strcmp(admins[i].username, username) == 0 &&
            strcmp(admins[i].password, password) == 0) {
            printf("Login successful. Welcome, Admin.\n");
            adminMenu();
            return;
        }
    }
    printf("Invalid username or password.\n");
}

static void instructorLogin(void) {
    Instructor instructors[MAX_RECORDS];
    char       username[MAX_USERNAME];
    char       password[MAX_PASSWORD];
    int        count = loadInstructors(instructors, MAX_RECORDS);
    int        i;

    printf("\n--- Instructor Login ---\n");
    readLine("Username: ", username, sizeof(username));
    readLine("Password: ", password, sizeof(password));

    for (i = 0; i < count; i++) {
        if (strcmp(instructors[i].username, username) == 0 &&
            strcmp(instructors[i].password, password) == 0) {
            printf("Login successful. Welcome, %s.\n", instructors[i].name);
            instructorMenu(instructors[i]);
            return;
        }
    }
    printf("Invalid username or password.\n");
}

static void studentLogin(void) {
    Student students[MAX_RECORDS];
    char    username[MAX_USERNAME];
    char    password[MAX_PASSWORD];
    int     count = loadStudents(students, MAX_RECORDS);
    int     i;

    printf("\n--- Student Login ---\n");
    readLine("Username: ", username, sizeof(username));
    readLine("Password: ", password, sizeof(password));

    for (i = 0; i < count; i++) {
        if (strcmp(students[i].username, username) == 0 &&
            strcmp(students[i].password, password) == 0) {
            printf("Login successful. Welcome, %s.\n", students[i].name);
            studentMenu(students[i]);
            return;
        }
    }
    printf("Invalid username or password.\n");
}

/* ── Student sign-up ─────────────────────────────────────────────────── */

static void studentSignup(void) {
    Student students[MAX_RECORDS];
    Student student;
    int     count = loadStudents(students, MAX_RECORDS);

    if (count >= MAX_RECORDS) {
        printf("Student storage is full.\n");
        return;
    }

    printf("\n--- Student Sign Up ---\n");
    memset(&student, 0, sizeof(Student));

    /* ID */
    student.id = readInt("Student ID (up to 8 digits): ", 1, 99999999);
    if (findStudentById(students, count, student.id) != -1) {
        printf("A student with this ID already exists.\n");
        return;
    }

    /* Name */
    readLine("Full name: ", student.name, sizeof(student.name));
    if (strlen(student.name) == 0) { printf("Name cannot be blank.\n"); return; }

    /* Username */
    readLine("Username: ", student.username, sizeof(student.username));
    if (strlen(student.username) == 0) { printf("Username cannot be blank.\n"); return; }
    if (usernameExists(student.username)) { printf("This username is already taken.\n"); return; }

    /* Password — must be at least 4 characters */
    while (1) {
        readLine("Password (min 4 characters): ", student.password, sizeof(student.password));
        if (strlen(student.password) == 0) {
            printf("Password cannot be blank.\n");
        } else if (strlen(student.password) < 4) {
            printf("Password must be at least 4 characters.\n");
        } else {
            break;
        }
    }

    /* Program */
    selectProgram(student.program, sizeof(student.program));

    /* Semester 1-8 only */
    student.semester = readInt("Semester (1-8): ", 1, 8);

    student.courseCount = 0;
    strncpy(student.remarks, "No remarks yet.", sizeof(student.remarks) - 1);

    students[count++] = student;
    if (saveStudents(students, count)) {
        printf("Sign up complete! You can now log in.\n");
    }
}

/* ── Menus ───────────────────────────────────────────────────────────── */

static void adminMenu(void) {
    int choice;
    do {
        printf("\n--- Admin Menu ---\n");
        printf("1. Manage Instructors\n");
        printf("2. Manage Students\n");
        printf("3. Logout\n");
        choice = readInt("Choose an option: ", 1, 3);
        switch (choice) {
            case 1: manageInstructors(); break;
            case 2: manageStudents(0);  break;
            case 3: printf("Logged out.\n"); break;
        }
    } while (choice != 3);
}

static void instructorMenu(Instructor instructor) {
    int choice;
    do {
        printf("\n--- Instructor Menu (%s) ---\n", instructor.name);
        printf("1. Manage Students\n");
        printf("2. View / Resolve Student Complaints\n");
        printf("3. Logout\n");
        choice = readInt("Choose an option: ", 1, 3);
        switch (choice) {
            case 1: manageStudents(instructor.id);        break;
            case 2: instructorComplaintMenu(instructor);  break;
            case 3: printf("Logged out.\n");              break;
        }
    } while (choice != 3);
}

static void studentMenu(Student student) {
    int     choice;
    Student students[MAX_RECORDS];
    int     count, index;

    do {
        /* Always reload so student sees up-to-date marks/remarks */
        count = loadStudents(students, MAX_RECORDS);
        index = findStudentById(students, count, student.id);
        if (index != -1) student = students[index];

        printf("\n--- Student Menu (%s) ---\n", student.name);
        printf("1. View GPA\n");
        printf("2. View Transcript\n");
        printf("3. View Teacher Remarks\n");
        printf("4. View Class Ranking\n");
        printf("5. Submit Marks Complaint\n");
        printf("6. View My Complaints\n");
        printf("7. Logout\n");
        choice = readInt("Choose an option: ", 1, 7);

        switch (choice) {
            case 1:
                if (student.courseCount == 0) {
                    printf("No courses enrolled yet. GPA: 0.00\n");
                } else {
                    printf("GPA: %.2f\n", calculateGPA(student));
                }
                break;
            case 2: displayStudentTranscript(student);       break;
            case 3: printf("Teacher Remarks: %s\n", student.remarks); break;
            case 4: displayStudentRanking(student.id);       break;
            case 5: submitComplaint(student);                break;
            case 6: displayStudentComplaints(student.id);    break;
            case 7: printf("Logged out.\n");                 break;
        }
    } while (choice != 7);
}

/* ── Instructor / Student management menus ───────────────────────────── */

static void manageInstructors(void) {
    int choice;
    do {
        printf("\n--- Instructor Management ---\n");
        printf("1. Add Instructor\n");
        printf("2. Delete Instructor\n");
        printf("3. View All Instructors\n");
        printf("4. Search Instructor\n");
        printf("5. Edit Instructor\n");
        printf("6. Back\n");
        choice = readInt("Choose an option: ", 1, 6);
        switch (choice) {
            case 1: addInstructor();    break;
            case 2: deleteInstructor(); break;
            case 3: viewInstructors();  break;
            case 4: searchInstructor(); break;
            case 5: editInstructor();   break;
            case 6: break;
        }
    } while (choice != 6);
}

static void manageStudents(int actorInstructorId) {
    int choice;
    do {
        printf("\n--- Student Management ---\n");
        printf("1. Add Student\n");
        printf("2. Delete Student\n");
        printf("3. View All Students\n");
        printf("4. Search Student\n");
        printf("5. Edit Student\n");
        printf("6. Back\n");
        choice = readInt("Choose an option: ", 1, 6);
        switch (choice) {
            case 1: addStudent(actorInstructorId);  break;
            case 2: deleteStudent();                break;
            case 3: viewStudents();                 break;
            case 4: searchStudent();                break;
            case 5: editStudent(actorInstructorId); break;
            case 6: break;
        }
    } while (choice != 6);
}

/* ── Instructor CRUD ─────────────────────────────────────────────────── */

static void addInstructor(void) {
    Instructor instructors[MAX_RECORDS];
    Instructor instructor;
    int        count = loadInstructors(instructors, MAX_RECORDS);

    if (count >= MAX_RECORDS) { printf("Instructor storage is full.\n"); return; }

    memset(&instructor, 0, sizeof(Instructor));
    printf("\n--- Add Instructor ---\n");

    instructor.id = readInt("Instructor ID (up to 8 digits): ", 1, 99999999);
    if (findInstructorById(instructors, count, instructor.id) != -1) {
        printf("An instructor with this ID already exists.\n");
        return;
    }

    readLine("Full name: ", instructor.name, sizeof(instructor.name));
    if (strlen(instructor.name) == 0) { printf("Name cannot be blank.\n"); return; }

    readLine("Department: ", instructor.department, sizeof(instructor.department));
    if (strlen(instructor.department) == 0) { printf("Department cannot be blank.\n"); return; }

    readLine("Username: ", instructor.username, sizeof(instructor.username));
    if (strlen(instructor.username) == 0) { printf("Username cannot be blank.\n"); return; }
    if (usernameExists(instructor.username)) { printf("This username is already taken.\n"); return; }

    while (1) {
        readLine("Password (min 4 characters): ", instructor.password, sizeof(instructor.password));
        if (strlen(instructor.password) == 0)  { printf("Password cannot be blank.\n"); }
        else if (strlen(instructor.password) < 4) { printf("Password must be at least 4 characters.\n"); }
        else break;
    }

    instructors[count++] = instructor;
    if (saveInstructors(instructors, count))
        printf("Instructor added successfully.\n");
}

static void deleteInstructor(void) {
    Instructor instructors[MAX_RECORDS];
    int        count = loadInstructors(instructors, MAX_RECORDS);
    int        id, index, i;

    if (count == 0) { printf("No instructors to delete.\n"); return; }

    id    = readInt("Instructor ID to delete: ", 1, 99999999);
    index = findInstructorById(instructors, count, id);
    if (index == -1) { printf("Instructor not found.\n"); return; }

    printf("Are you sure you want to delete '%s'? (y/n): ", instructors[index].name);
    {
        char ans[4];
        readLine("", ans, sizeof(ans));
        if (ans[0] != 'y' && ans[0] != 'Y') { printf("Cancelled.\n"); return; }
    }

    for (i = index; i < count - 1; i++) instructors[i] = instructors[i + 1];
    count--;
    if (saveInstructors(instructors, count))
        printf("Instructor deleted.\n");
}

static void viewInstructors(void) {
    Instructor instructors[MAX_RECORDS];
    int        count = loadInstructors(instructors, MAX_RECORDS);
    int        i;

    printf("\n--- All Instructors (%d) ---\n", count);
    if (count == 0) { printf("No instructors found.\n"); return; }

    printf("%-10s %-28s %-24s %-20s\n", "ID", "Name", "Department", "Username");
    printSeparator();
    for (i = 0; i < count; i++) {
        printf("%-10d %-28s %-24s %-20s\n",
               instructors[i].id, instructors[i].name,
               instructors[i].department, instructors[i].username);
    }
}

static void searchInstructor(void) {
    Instructor instructors[MAX_RECORDS];
    char       key[MAX_NAME];
    int        count = loadInstructors(instructors, MAX_RECORDS);
    int        found = 0, id, i;

    readLine("Search by ID, name, username, or department: ", key, sizeof(key));
    if (strlen(key) == 0) { printf("Search term cannot be blank.\n"); return; }

    id = atoi(key);
    for (i = 0; i < count; i++) {
        if ((id > 0 && instructors[i].id == id) ||
            containsIgnoreCase(instructors[i].name,       key) ||
            containsIgnoreCase(instructors[i].username,   key) ||
            containsIgnoreCase(instructors[i].department, key)) {
            printf("ID: %-10d | Name: %-28s | Dept: %-24s | User: %s\n",
                   instructors[i].id, instructors[i].name,
                   instructors[i].department, instructors[i].username);
            found = 1;
        }
    }
    if (!found) printf("No matching instructor found.\n");
}

static void editInstructor(void) {
    Instructor instructors[MAX_RECORDS];
    Student    students[MAX_RECORDS];
    int        count = loadInstructors(instructors, MAX_RECORDS);
    int        studentCount = loadStudents(students, MAX_RECORDS);
    int        id, index;
    char       newUsername[MAX_USERNAME];

    if (count == 0) { printf("No instructors to edit.\n"); return; }

    id    = readInt("Instructor ID to edit: ", 1, 99999999);
    index = findInstructorById(instructors, count, id);
    if (index == -1) { printf("Instructor not found.\n"); return; }

    printf("\nEditing: %s  (leave blank to keep current value)\n", instructors[index].name);

    copyIfNotBlank("New name: ",       instructors[index].name,       sizeof(instructors[index].name));
    copyIfNotBlank("New department: ", instructors[index].department, sizeof(instructors[index].department));

    readLine("New username (blank to keep): ", newUsername, sizeof(newUsername));
    if (strlen(newUsername) > 0) {
        int existing = findInstructorByUsername(instructors, count, newUsername);
        if (existing != -1 && existing != index) {
            printf("Username already used by another instructor.\n"); return;
        }
        if (strcmp(newUsername, "admin") == 0 ||
            findStudentByUsername(students, studentCount, newUsername) != -1) {
            printf("Username already in use.\n"); return;
        }
        strncpy(instructors[index].username, newUsername, sizeof(instructors[index].username) - 1);
        instructors[index].username[sizeof(instructors[index].username) - 1] = '\0';
    }

    copyIfNotBlank("New password (blank to keep): ", instructors[index].password,
                   sizeof(instructors[index].password));

    if (saveInstructors(instructors, count))
        printf("Instructor updated successfully.\n");
}

/* ── Student CRUD ────────────────────────────────────────────────────── */

static void addStudent(int actorInstructorId) {
    Student    students[MAX_RECORDS];
    Instructor instructors[MAX_RECORDS];
    Student    student;
    int        count          = loadStudents(students, MAX_RECORDS);
    int        instructorCount = loadInstructors(instructors, MAX_RECORDS);
    int        addCourses, i;

    if (count >= MAX_RECORDS) { printf("Student storage is full.\n"); return; }

    memset(&student, 0, sizeof(Student));
    printf("\n--- Add Student ---\n");

    student.id = readInt("Student ID (up to 8 digits): ", 1, 99999999);
    if (findStudentById(students, count, student.id) != -1) {
        printf("A student with this ID already exists.\n"); return;
    }

    readLine("Full name: ", student.name, sizeof(student.name));
    if (strlen(student.name) == 0) { printf("Name cannot be blank.\n"); return; }

    readLine("Username: ", student.username, sizeof(student.username));
    if (strlen(student.username) == 0) { printf("Username cannot be blank.\n"); return; }
    if (usernameExists(student.username)) { printf("Username already taken.\n"); return; }

    while (1) {
        readLine("Password (min 4 characters): ", student.password, sizeof(student.password));
        if (strlen(student.password) == 0)  { printf("Password cannot be blank.\n"); }
        else if (strlen(student.password) < 4) { printf("Password must be at least 4 characters.\n"); }
        else break;
    }

    selectProgram(student.program, sizeof(student.program));
    student.semester = readInt("Semester (1-8): ", 1, 8);
    strncpy(student.remarks, "No remarks yet.", sizeof(student.remarks) - 1);

    addCourses = readInt("Number of courses to add now (0-8): ", 0, MAX_COURSES);
    for (i = 0; i < addCourses; i++) {
        Course course;
        memset(&course, 0, sizeof(Course));
        printf("\nCourse %d of %d\n", i + 1, addCourses);

        readLine("Course code: ", course.code, sizeof(course.code));
        if (strlen(course.code) == 0) { printf("Course code cannot be blank. Skipping.\n"); continue; }
        if (findCourseByCode(&student, course.code) != -1) {
            printf("Course '%s' already added. Skipping.\n", course.code); continue;
        }

        readLine("Course title: ", course.title, sizeof(course.title));
        if (strlen(course.title) == 0) { printf("Course title cannot be blank. Skipping.\n"); continue; }

        course.credits = readInt("Credit hours (1-6): ", 1, 6);
        course.marks   = readFloat("Marks (0-100): ", 0.0f, 100.0f);

        if (actorInstructorId > 0) {
            course.instructorId = actorInstructorId;
        } else {
            course.instructorId = readInt("Instructor ID: ", 1, 99999999);
            if (findInstructorById(instructors, instructorCount, course.instructorId) == -1)
                printf("Warning: no instructor found with that ID.\n");
        }
        student.courses[student.courseCount++] = course;
    }

    students[count++] = student;
    if (saveStudents(students, count))
        printf("Student added successfully.\n");
}

static void deleteStudent(void) {
    Student students[MAX_RECORDS];
    int     count = loadStudents(students, MAX_RECORDS);
    int     id, index, i;

    if (count == 0) { printf("No students to delete.\n"); return; }

    id    = readInt("Student ID to delete: ", 1, 99999999);
    index = findStudentById(students, count, id);
    if (index == -1) { printf("Student not found.\n"); return; }

    printf("Are you sure you want to delete '%s'? (y/n): ", students[index].name);
    {
        char ans[4];
        readLine("", ans, sizeof(ans));
        if (ans[0] != 'y' && ans[0] != 'Y') { printf("Cancelled.\n"); return; }
    }

    for (i = index; i < count - 1; i++) students[i] = students[i + 1];
    count--;
    if (saveStudents(students, count))
        printf("Student deleted.\n");
}

static void viewStudents(void) {
    Student students[MAX_RECORDS];
    int     count = loadStudents(students, MAX_RECORDS);
    int     i;

    printf("\n--- All Students (%d) ---\n", count);
    if (count == 0) { printf("No students found.\n"); return; }
    for (i = 0; i < count; i++) displayStudentSummary(students[i]);
}

static void searchStudent(void) {
    Student students[MAX_RECORDS];
    char    key[MAX_NAME];
    int     count = loadStudents(students, MAX_RECORDS);
    int     found = 0, id, i;

    readLine("Search by ID, name, username, or program: ", key, sizeof(key));
    if (strlen(key) == 0) { printf("Search term cannot be blank.\n"); return; }

    id = atoi(key);
    for (i = 0; i < count; i++) {
        if ((id > 0 && students[i].id == id) ||
            containsIgnoreCase(students[i].name,     key) ||
            containsIgnoreCase(students[i].username, key) ||
            containsIgnoreCase(students[i].program,  key)) {
            displayStudentSummary(students[i]);
            found = 1;
        }
    }
    if (!found) printf("No matching student found.\n");
}

static void editStudent(int actorInstructorId) {
    Student    students[MAX_RECORDS];
    Instructor instructors[MAX_RECORDS];
    int        count          = loadStudents(students, MAX_RECORDS);
    int        instructorCount = loadInstructors(instructors, MAX_RECORDS);
    int        id, index, choice;

    if (count == 0) { printf("No students to edit.\n"); return; }

    id    = readInt("Student ID to edit: ", 1, 99999999);
    index = findStudentById(students, count, id);
    if (index == -1) { printf("Student not found.\n"); return; }

    do {
        printf("\n--- Edit Student: %s ---\n", students[index].name);
        printf("1. Edit basic information\n");
        printf("2. Edit teacher remarks\n");
        printf("3. Manage courses and marks\n");
        printf("4. Back\n");
        choice = readInt("Choose an option: ", 1, 4);

        switch (choice) {

            case 1: {
                char       newUsername[MAX_USERNAME];
                Instructor allInst[MAX_RECORDS];
                int        allInstCount = loadInstructors(allInst, MAX_RECORDS);

                printf("\nEditing basic info for %s (blank = keep current).\n",
                       students[index].name);

                copyIfNotBlank("New name (blank to keep): ",
                               students[index].name, sizeof(students[index].name));

                readLine("New username (blank to keep): ", newUsername, sizeof(newUsername));
                if (strlen(newUsername) > 0) {
                    int existing = findStudentByUsername(students, count, newUsername);
                    if (existing != -1 && existing != index) {
                        printf("Username already used by another student.\n"); break;
                    }
                    if (strcmp(newUsername, "admin") == 0 ||
                        findInstructorByUsername(allInst, allInstCount, newUsername) != -1) {
                        printf("Username already in use.\n"); break;
                    }
                    strncpy(students[index].username, newUsername,
                            sizeof(students[index].username) - 1);
                    students[index].username[sizeof(students[index].username) - 1] = '\0';
                }

                copyIfNotBlank("New password (blank to keep): ",
                               students[index].password, sizeof(students[index].password));

                /* Program — show current, ask whether to change */
                printf("Current program: %s\n", students[index].program);
                {
                    char ans[4];
                    readLine("Change program? (y/n): ", ans, sizeof(ans));
                    if (ans[0] == 'y' || ans[0] == 'Y')
                        selectProgram(students[index].program, sizeof(students[index].program));
                }

                /* Semester — show current, allow update */
                printf("Current semester: %d\n", students[index].semester);
                {
                    char ans[4];
                    readLine("Change semester? (y/n): ", ans, sizeof(ans));
                    if (ans[0] == 'y' || ans[0] == 'Y')
                        students[index].semester = readInt("New semester (1-8): ", 1, 8);
                }

                if (saveStudents(students, count))
                    printf("Basic information updated.\n");
                break;
            }

            case 2:
                if (actorInstructorId == 0) {
                    /* Admin editing remarks */
                    readLine("Teacher remarks: ", students[index].remarks,
                             sizeof(students[index].remarks));
                    if (strlen(students[index].remarks) == 0)
                        strncpy(students[index].remarks, "No remarks yet.",
                                sizeof(students[index].remarks) - 1);
                    if (saveStudents(students, count))
                        printf("Remarks updated.\n");
                } else {
                    /* Instructor editing remarks */
                    readLine("Enter remarks: ", students[index].remarks,
                             sizeof(students[index].remarks));
                    if (strlen(students[index].remarks) == 0)
                        strncpy(students[index].remarks, "No remarks yet.",
                                sizeof(students[index].remarks) - 1);
                    if (saveStudents(students, count))
                        printf("Remarks updated.\n");
                }
                break;

            case 3: {
                int courseChoice;
                do {
                    printf("\n--- Course Management for %s ---\n", students[index].name);
                    printf("Courses enrolled: %d / %d\n",
                           students[index].courseCount, MAX_COURSES);
                    printf("1. Add course\n");
                    printf("2. Edit course / marks\n");
                    printf("3. Delete course\n");
                    printf("4. View transcript\n");
                    printf("5. Back\n");
                    courseChoice = readInt("Choose an option: ", 1, 5);

                    switch (courseChoice) {

                        case 1: {
                            Course course;
                            if (students[index].courseCount >= MAX_COURSES) {
                                printf("Maximum courses (%d) reached.\n", MAX_COURSES); break;
                            }
                            memset(&course, 0, sizeof(Course));

                            readLine("Course code: ", course.code, sizeof(course.code));
                            if (strlen(course.code) == 0) { printf("Code cannot be blank.\n"); break; }
                            if (findCourseByCode(&students[index], course.code) != -1) {
                                printf("Course '%s' already exists for this student.\n",
                                       course.code); break;
                            }

                            readLine("Course title: ", course.title, sizeof(course.title));
                            if (strlen(course.title) == 0) { printf("Title cannot be blank.\n"); break; }

                            course.credits = readInt("Credit hours (1-6): ", 1, 6);
                            course.marks   = readFloat("Marks (0-100): ", 0.0f, 100.0f);

                            if (actorInstructorId > 0) {
                                course.instructorId = actorInstructorId;
                            } else {
                                course.instructorId = readInt("Instructor ID: ", 1, 99999999);
                                if (findInstructorById(instructors, instructorCount,
                                                       course.instructorId) == -1)
                                    printf("Warning: no instructor found with that ID.\n");
                            }
                            students[index].courses[students[index].courseCount++] = course;
                            if (saveStudents(students, count)) printf("Course added.\n");
                            break;
                        }

                        case 2: {
                            char code[MAX_CODE];
                            int  ci;
                            readLine("Course code to edit: ", code, sizeof(code));
                            ci = findCourseByCode(&students[index], code);
                            if (ci == -1) { printf("Course not found.\n"); break; }

                            if (actorInstructorId > 0 &&
                                students[index].courses[ci].instructorId != actorInstructorId) {
                                printf("Only the assigned instructor can edit this course.\n"); break;
                            }

                            printf("Current title: %s\n", students[index].courses[ci].title);
                            copyIfNotBlank("New title (blank to keep): ",
                                           students[index].courses[ci].title,
                                           sizeof(students[index].courses[ci].title));

                            printf("Current credits: %d\n", students[index].courses[ci].credits);
                            students[index].courses[ci].credits =
                                readInt("Credit hours (1-6): ", 1, 6);

                            printf("Current marks: %.2f\n", students[index].courses[ci].marks);
                            students[index].courses[ci].marks =
                                readFloat("New marks (0-100): ", 0.0f, 100.0f);

                            if (actorInstructorId == 0) {
                                printf("Current instructor ID: %d\n",
                                       students[index].courses[ci].instructorId);
                                students[index].courses[ci].instructorId =
                                    readInt("New instructor ID: ", 1, 99999999);
                            }

                            if (saveStudents(students, count)) printf("Course updated.\n");
                            break;
                        }

                        case 3: {
                            char code[MAX_CODE];
                            int  ci, i;
                            readLine("Course code to delete: ", code, sizeof(code));
                            ci = findCourseByCode(&students[index], code);
                            if (ci == -1) { printf("Course not found.\n"); break; }

                            if (actorInstructorId > 0 &&
                                students[index].courses[ci].instructorId != actorInstructorId) {
                                printf("Only the assigned instructor can delete this course.\n"); break;
                            }

                            printf("Delete course '%s - %s'? (y/n): ",
                                   students[index].courses[ci].code,
                                   students[index].courses[ci].title);
                            {
                                char ans[4];
                                readLine("", ans, sizeof(ans));
                                if (ans[0] != 'y' && ans[0] != 'Y') { printf("Cancelled.\n"); break; }
                            }

                            for (i = ci; i < students[index].courseCount - 1; i++)
                                students[index].courses[i] = students[index].courses[i + 1];
                            students[index].courseCount--;
                            if (saveStudents(students, count)) printf("Course deleted.\n");
                            break;
                        }

                        case 4: displayStudentTranscript(students[index]); break;
                        case 5: break;
                    }
                } while (courseChoice != 5);
                break;
            }

            case 4: break;
        }
    } while (choice != 4);
}

/* ── Complaint handling ──────────────────────────────────────────────── */

static void instructorComplaintMenu(Instructor instructor) {
    Complaint complaints[MAX_RECORDS];
    Student   students[MAX_RECORDS];
    int       complaintCount = loadComplaints(complaints, MAX_RECORDS);
    int       studentCount   = loadStudents(students, MAX_RECORDS);
    int       found = 0, i, complaintId, complaintIndex = -1;
    int       studentIndex, courseIndex, choice;

    printf("\n--- Complaints for %s ---\n", instructor.name);
    for (i = 0; i < complaintCount; i++) {
        if (complaints[i].instructorId == instructor.id) {
            printf("ID: %-4d | Student ID: %-10d | Course: %-10s | Status: %s\n",
                   complaints[i].id, complaints[i].studentId,
                   complaints[i].courseCode, complaints[i].status);
            printf("  Message: %s\n", complaints[i].message);
            found = 1;
        }
    }

    if (!found) { printf("No complaints assigned to you.\n"); return; }

    complaintId = readInt("Enter complaint ID to act on (0 to cancel): ", 0, 99999999);
    if (complaintId == 0) return;

    for (i = 0; i < complaintCount; i++) {
        if (complaints[i].id == complaintId &&
            complaints[i].instructorId == instructor.id) {
            complaintIndex = i; break;
        }
    }
    if (complaintIndex == -1) { printf("Complaint not found.\n"); return; }

    /* Prevent acting on already-closed complaints */
    if (strcmp(complaints[complaintIndex].status, "RESOLVED") == 0 ||
        strcmp(complaints[complaintIndex].status, "REJECTED")  == 0) {
        printf("This complaint is already %s.\n", complaints[complaintIndex].status);
        return;
    }

    studentIndex = findStudentById(students, studentCount,
                                   complaints[complaintIndex].studentId);
    if (studentIndex == -1) {
        printf("The student for this complaint no longer exists.\n"); return;
    }

    courseIndex = findCourseByCode(&students[studentIndex],
                                   complaints[complaintIndex].courseCode);
    if (courseIndex == -1) {
        printf("The course for this complaint no longer exists.\n"); return;
    }

    printf("\nComplaint ID %d  |  Course: %s  |  Current marks: %.2f\n",
           complaintId,
           students[studentIndex].courses[courseIndex].code,
           students[studentIndex].courses[courseIndex].marks);
    printf("1. Update marks and resolve\n");
    printf("2. Reject complaint\n");
    printf("3. Cancel\n");
    choice = readInt("Choose an option: ", 1, 3);

    switch (choice) {
        case 1:
            students[studentIndex].courses[courseIndex].marks =
                readFloat("New marks (0-100): ", 0.0f, 100.0f);
            strncpy(complaints[complaintIndex].status, "RESOLVED",
                    sizeof(complaints[complaintIndex].status) - 1);
            saveStudents(students, studentCount);
            saveComplaints(complaints, complaintCount);
            printf("Marks updated and complaint resolved.\n");
            break;
        case 2:
            strncpy(complaints[complaintIndex].status, "REJECTED",
                    sizeof(complaints[complaintIndex].status) - 1);
            saveComplaints(complaints, complaintCount);
            printf("Complaint rejected.\n");
            break;
        case 3:
            printf("No changes made.\n");
            break;
    }
}

static void submitComplaint(Student student) {
    Complaint complaints[MAX_RECORDS];
    Complaint complaint;
    int       count = loadComplaints(complaints, MAX_RECORDS);
    char      code[MAX_CODE];
    int       courseIndex, i;

    if (count >= MAX_RECORDS) { printf("Complaint storage is full.\n"); return; }
    if (student.courseCount == 0) {
        printf("You have no courses to file a complaint for.\n"); return;
    }

    /* Check for existing PENDING complaint for same course */
    displayStudentTranscript(student);
    readLine("Enter course code for complaint: ", code, sizeof(code));
    if (strlen(code) == 0) { printf("Course code cannot be blank.\n"); return; }

    courseIndex = findCourseByCode(&student, code);
    if (courseIndex == -1) { printf("Course not found in your transcript.\n"); return; }

    for (i = 0; i < count; i++) {
        if (complaints[i].studentId == student.id &&
            strcmp(complaints[i].courseCode, student.courses[courseIndex].code) == 0 &&
            strcmp(complaints[i].status, "PENDING") == 0) {
            printf("You already have a pending complaint for this course (ID: %d).\n",
                   complaints[i].id);
            return;
        }
    }

    if (student.courses[courseIndex].instructorId == 0) {
        printf("No instructor is assigned to this course. Cannot submit complaint.\n");
        return;
    }

    memset(&complaint, 0, sizeof(Complaint));
    complaint.id           = nextComplaintId();
    complaint.studentId    = student.id;
    complaint.instructorId = student.courses[courseIndex].instructorId;
    strncpy(complaint.courseCode, student.courses[courseIndex].code,
            sizeof(complaint.courseCode) - 1);
    readLine("Describe your marks issue: ", complaint.message, sizeof(complaint.message));
    if (strlen(complaint.message) == 0) { printf("Complaint message cannot be blank.\n"); return; }
    strncpy(complaint.status, "PENDING", sizeof(complaint.status) - 1);

    complaints[count++] = complaint;
    if (saveComplaints(complaints, count))
        printf("Complaint submitted (ID: %d) to instructor ID %d.\n",
               complaint.id, complaint.instructorId);
}

static void displayStudentComplaints(int studentId) {
    Complaint complaints[MAX_RECORDS];
    int       count = loadComplaints(complaints, MAX_RECORDS);
    int       found = 0, i;

    printf("\n--- My Complaints ---\n");
    for (i = 0; i < count; i++) {
        if (complaints[i].studentId == studentId) {
            printf("ID: %-4d | Course: %-10s | Instructor ID: %-10d | Status: %s\n",
                   complaints[i].id, complaints[i].courseCode,
                   complaints[i].instructorId, complaints[i].status);
            printf("  Message: %s\n", complaints[i].message);
            found = 1;
        }
    }
    if (!found) printf("No complaints found.\n");
}

/* ── Display helpers ─────────────────────────────────────────────────── */

static void displayStudentSummary(Student student) {
    printf("ID: %-10d | Name: %-24s | Program: %-26s | Sem: %d | GPA: %.2f | Courses: %d\n",
           student.id, student.name, student.program,
           student.semester, calculateGPA(student), student.courseCount);
}

static void displayStudentTranscript(Student student) {
    int i;
    printSeparator();
    printf("  Transcript: %s  (ID: %d)\n", student.name, student.id);
    printf("  Program: %s  |  Semester: %d\n", student.program, student.semester);
    printSeparator();

    if (student.courseCount == 0) {
        printf("  No courses enrolled yet.\n");
        printSeparator();
        return;
    }

    printf("%-14s %-30s %-9s %-8s %-8s %s\n",
           "Code", "Title", "Credits", "Marks", "Grade", "Instructor ID");
    printSeparator();
    for (i = 0; i < student.courseCount; i++) {
        printf("%-14s %-30s %-9d %-8.2f %-8s %d\n",
               student.courses[i].code,
               student.courses[i].title,
               student.courses[i].credits,
               student.courses[i].marks,
               gradeLetter(student.courses[i].marks),
               student.courses[i].instructorId);
    }
    printSeparator();
    printf("  GPA: %.2f\n", calculateGPA(student));
    printSeparator();
}

static void displayStudentRanking(int studentId) {
    Student students[MAX_RECORDS];
    Student sorted[MAX_RECORDS];
    int     count = loadStudents(students, MAX_RECORDS);
    int     i, j, rank = -1;

    if (count == 0) { printf("No student records found.\n"); return; }

    for (i = 0; i < count; i++) sorted[i] = students[i];

    /* Bubble sort descending by GPA; tie-break by lower ID first */
    for (i = 0; i < count - 1; i++) {
        for (j = i + 1; j < count; j++) {
            float a = calculateGPA(sorted[i]);
            float b = calculateGPA(sorted[j]);
            if (b > a || (b == a && sorted[j].id < sorted[i].id)) {
                Student tmp = sorted[i]; sorted[i] = sorted[j]; sorted[j] = tmp;
            }
        }
    }

    printf("\n--- Class Ranking (%d students) ---\n", count);
    printf("%-6s %-10s %-26s %-8s\n", "Rank", "ID", "Name", "GPA");
    printSeparator();
    for (i = 0; i < count; i++) {
        int isMe = (sorted[i].id == studentId);
        printf("%-6d %-10d %-26s %-8.2f%s\n",
               i + 1, sorted[i].id, sorted[i].name,
               calculateGPA(sorted[i]),
               isMe ? "  <-- You" : "");
        if (isMe) rank = i + 1;
    }
    printSeparator();
    if (rank != -1)
        printf("Your rank: %d out of %d students.\n", rank, count);
}

/* ── Utility / lookup functions ──────────────────────────────────────── */

static int findInstructorById(Instructor instructors[], int count, int id) {
    int i;
    for (i = 0; i < count; i++) if (instructors[i].id == id) return i;
    return -1;
}

static int findInstructorByUsername(Instructor instructors[], int count, const char *username) {
    int i;
    for (i = 0; i < count; i++)
        if (strcmp(instructors[i].username, username) == 0) return i;
    return -1;
}

static int findStudentById(Student students[], int count, int id) {
    int i;
    for (i = 0; i < count; i++) if (students[i].id == id) return i;
    return -1;
}

static int findStudentByUsername(Student students[], int count, const char *username) {
    int i;
    for (i = 0; i < count; i++)
        if (strcmp(students[i].username, username) == 0) return i;
    return -1;
}

static int findCourseByCode(Student *student, const char *code) {
    int i;
    for (i = 0; i < student->courseCount; i++)
        if (strcmp(student->courses[i].code, code) == 0) return i;
    return -1;
}

static int nextComplaintId(void) {
    Complaint complaints[MAX_RECORDS];
    int count = loadComplaints(complaints, MAX_RECORDS);
    int maxId = 0, i;
    for (i = 0; i < count; i++) if (complaints[i].id > maxId) maxId = complaints[i].id;
    return maxId + 1;
}

static int usernameExists(const char *username) {
    Instructor instructors[MAX_RECORDS];
    Student    students[MAX_RECORDS];
    int        ic = loadInstructors(instructors, MAX_RECORDS);
    int        sc = loadStudents(students, MAX_RECORDS);
    if (strcmp(username, "admin") == 0) return 1;
    if (findInstructorByUsername(instructors, ic, username) != -1) return 1;
    if (findStudentByUsername   (students,    sc, username) != -1) return 1;
    return 0;
}

/* ── Grade helpers ───────────────────────────────────────────────────── */

static float gradePoint(float marks) {
    if (marks >= 85.0f) return 4.0f;
    if (marks >= 80.0f) return 3.7f;
    if (marks >= 75.0f) return 3.3f;
    if (marks >= 70.0f) return 3.0f;
    if (marks >= 65.0f) return 2.7f;
    if (marks >= 60.0f) return 2.3f;
    if (marks >= 55.0f) return 2.0f;
    if (marks >= 50.0f) return 1.0f;
    return 0.0f;
}

static const char *gradeLetter(float marks) {
    if (marks >= 85.0f) return "A";
    if (marks >= 80.0f) return "A-";
    if (marks >= 75.0f) return "B+";
    if (marks >= 70.0f) return "B";
    if (marks >= 65.0f) return "B-";
    if (marks >= 60.0f) return "C+";
    if (marks >= 55.0f) return "C";
    if (marks >= 50.0f) return "D";
    return "F";
}

static float calculateGPA(Student student) {
    float weightedPoints = 0.0f;
    int   totalCredits   = 0, i;
    for (i = 0; i < student.courseCount; i++) {
        weightedPoints += gradePoint(student.courses[i].marks) * (float)student.courses[i].credits;
        totalCredits   += student.courses[i].credits;
    }
    if (totalCredits == 0) return 0.0f;
    return weightedPoints / (float)totalCredits;
}

static int containsIgnoreCase(const char *text, const char *key) {
    char lowerText[256], lowerKey[256];
    int  i;
    if (!key || key[0] == '\0') return 0;
    for (i = 0; text[i] && i < (int)sizeof(lowerText) - 1; i++)
        lowerText[i] = (char)tolower((unsigned char)text[i]);
    lowerText[i] = '\0';
    for (i = 0; key[i]  && i < (int)sizeof(lowerKey)  - 1; i++)
        lowerKey[i]  = (char)tolower((unsigned char)key[i]);
    lowerKey[i] = '\0';
    return strstr(lowerText, lowerKey) != NULL;
}

/* ── I/O helpers ─────────────────────────────────────────────────────── */

static void readLine(const char *prompt, char *buffer, int size) {
    if (prompt && prompt[0] != '\0') printf("%s", prompt);
    if (fgets(buffer, size, stdin) == NULL) { buffer[0] = '\0'; return; }
    trimNewline(buffer);
}

static int readInt(const char *prompt, int min, int max) {
    char  buffer[64];
    char *endptr;
    long  value;
    while (1) {
        readLine(prompt, buffer, sizeof(buffer));
        value = strtol(buffer, &endptr, 10);
        if (buffer[0] != '\0' && *endptr == '\0' && value >= min && value <= max)
            return (int)value;
        printf("Please enter a number between %d and %d.\n", min, max);
    }
}

static float readFloat(const char *prompt, float min, float max) {
    char  buffer[64];
    char *endptr;
    float value;
    while (1) {
        readLine(prompt, buffer, sizeof(buffer));
        value = strtof(buffer, &endptr);
        if (buffer[0] != '\0' && *endptr == '\0' && value >= min && value <= max)
            return value;
        printf("Please enter a value between %.2f and %.2f.\n", min, max);
    }
}

static void trimNewline(char *text) {
    size_t len = strlen(text);
    while (len > 0 && (text[len - 1] == '\n' || text[len - 1] == '\r'))
        text[--len] = '\0';
}

static void copyIfNotBlank(const char *prompt, char *field, int size) {
    char buffer[256];
    readLine(prompt, buffer, sizeof(buffer));
    if (strlen(buffer) > 0) {
        strncpy(field, buffer, size - 1);
        field[size - 1] = '\0';
    }
}

static void selectProgram(char *field, int size) {
    const char *programs[] = {
        "BSCS",
        "BSAI",
        "BSIT",
        "BS Nursing",
        "BBA",
        "BS Accounting & Finance",
        "BS Islamic Studies"
    };
    const int programCount = 7;
    int choice, i;

    printf("\n--- Select Program ---\n");
    for (i = 0; i < programCount; i++)
        printf("  %d. %s\n", i + 1, programs[i]);
    printf("----------------------\n");
    choice = readInt("Enter program number: ", 1, programCount);
    strncpy(field, programs[choice - 1], size - 1);
    field[size - 1] = '\0';
    printf("Program selected: %s\n", field);
}

static void printSeparator(void) {
    printf("------------------------------------------------------------\n");
}

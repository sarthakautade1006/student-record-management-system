#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#define MAX_STUDENTS 100
#define NAME_LENGTH 100
#define SUBJECT_COUNT 3
#define FILE_NAME "students.dat"

typedef struct {
    int rollNumber;
    char name[NAME_LENGTH];
    int marks[SUBJECT_COUNT];
} Student;

int readInt(const char *prompt, int minimum, int maximum, int *value);
int readName(const char *prompt, char name[], size_t size);
int calculateTotal(const Student *student);
float calculateAverage(const Student *student);
void displayStudent(const Student *student);
void displayAllStudents(const Student students[], int count);
int findStudentByRoll(const Student students[], int count, int rollNumber);
void addStudent(Student students[], int *count);
int saveRecords(const Student students[], int count);
int loadRecords(Student students[], int maximum);

int main(void)
{
    Student students[MAX_STUDENTS];
    int count = loadRecords(students, MAX_STUDENTS);
    int choice;

    printf("Loaded %d student record(s).\n", count);

    while (1) {
        printf("\n--- Student Record and Result Management ---\n");
        printf("1. Add student\n");
        printf("2. Display all students\n");
        printf("3. Search by roll number\n");
        printf("4. Save records\n");
        printf("5. Exit\n");

        if (!readInt("Enter your choice: ", 1, 5, &choice)) {
            printf("\nInput ended. Exiting.\n");
            break;
        }

        switch (choice) {
            case 1:
                if (count >= MAX_STUDENTS) {
                    printf("The student record limit has been reached.\n");
                } else {
                    addStudent(students, &count);
                }
                break;

            case 2:
                displayAllStudents(students, count);
                break;

            case 3: {
                int rollNumber;

                if (!readInt("Enter roll number to search: ",
                             1, 2147483647, &rollNumber)) {
                    printf("\nInput ended. Exiting.\n");
                    return 0;
                }

                int index = findStudentByRoll(students, count, rollNumber);

                if (index == -1) {
                    printf("No student found with roll number %d.\n",
                           rollNumber);
                } else {
                    displayStudent(&students[index]);
                }
                break;
            }

            case 4:
                if (saveRecords(students, count)) {
                    printf("Records saved successfully.\n");
                } else {
                    printf("Could not save records.\n");
                }
                break;

            case 5:
                if (saveRecords(students, count)) {
                    printf("Records saved. Goodbye.\n");
                } else {
                    printf("Could not save records. Goodbye.\n");
                }
                return 0;
        }
    }

    return 0;
}

int readInt(const char *prompt, int minimum, int maximum, int *value)
{
    char line[128];

    while (1) {
        char *end;
        long parsedValue;

        printf("%s", prompt);

        if (fgets(line, sizeof(line), stdin) == NULL) {
            return 0;
        }

        errno = 0;
        parsedValue = strtol(line, &end, 10);

        if (end == line || errno == ERANGE) {
            printf("Please enter a valid whole number.\n");
            continue;
        }

        while (*end == ' ' || *end == '\t' || *end == '\n') {
            end++;
        }

        if (*end != '\0' || parsedValue < minimum || parsedValue > maximum) {
            printf("Enter a number from %d to %d.\n", minimum, maximum);
            continue;
        }

        *value = (int)parsedValue;
        return 1;
    }
}

int readName(const char *prompt, char name[], size_t size)
{
    while (1) {
        size_t length;

        printf("%s", prompt);

        if (fgets(name, (int)size, stdin) == NULL) {
            return 0;
        }

        length = strlen(name);

        if (length > 0 && name[length - 1] == '\n') {
            name[length - 1] = '\0';
        } else {
            int character;
            while ((character = getchar()) != '\n' && character != EOF) {
                /* Discard the remainder of an overlong input line. */
            }
        }

        if (name[0] == '\0') {
            printf("Name cannot be empty.\n");
            continue;
        }

        return 1;
    }
}

int calculateTotal(const Student *student)
{
    int total = 0;

    for (int i = 0; i < SUBJECT_COUNT; i++) {
        total += student->marks[i];
    }

    return total;
}

float calculateAverage(const Student *student)
{
    return (float)calculateTotal(student) / SUBJECT_COUNT;
}

void displayStudent(const Student *student)
{
    printf("\nRoll number: %d\n", student->rollNumber);
    printf("Name: %s\n", student->name);

    for (int i = 0; i < SUBJECT_COUNT; i++) {
        printf("Subject %d marks: %d\n", i + 1, student->marks[i]);
    }

    printf("Total: %d / %d\n",
           calculateTotal(student), SUBJECT_COUNT * 100);
    printf("Average: %.2f\n", calculateAverage(student));
}

void displayAllStudents(const Student students[], int count)
{
    if (count == 0) {
        printf("No student records to display.\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        displayStudent(&students[i]);
    }
}

int findStudentByRoll(const Student students[], int count, int rollNumber)
{
    for (int i = 0; i < count; i++) {
        if (students[i].rollNumber == rollNumber) {
            return i;
        }
    }

    return -1;
}

void addStudent(Student students[], int *count)
{
    Student newStudent;

    if (!readInt("Enter roll number: ", 1, 2147483647,
                 &newStudent.rollNumber)) {
        return;
    }

    if (findStudentByRoll(students, *count, newStudent.rollNumber) != -1) {
        printf("That roll number already exists.\n");
        return;
    }

    if (!readName("Enter student name: ",
                  newStudent.name, sizeof(newStudent.name))) {
        return;
    }

    for (int i = 0; i < SUBJECT_COUNT; i++) {
        char prompt[64];
        snprintf(prompt, sizeof(prompt), "Enter marks for subject %d (0-100): ",
                 i + 1);

        if (!readInt(prompt, 0, 100, &newStudent.marks[i])) {
            return;
        }
    }

    students[*count] = newStudent;
    (*count)++;

    printf("Student added successfully.\n");

    if (saveRecords(students, *count)) {
        printf("Records saved to %s.\n", FILE_NAME);
    } else {
        printf("Warning: records could not be saved to file.\n");
    }
}

int saveRecords(const Student students[], int count)
{
    FILE *file = fopen(FILE_NAME, "wb");

    if (file == NULL) {
        return 0;
    }

    if (fwrite(&count, sizeof(count), 1, file) != 1) {
        fclose(file);
        return 0;
    }

    if (count > 0 &&
        fwrite(students, sizeof(Student), (size_t)count, file) !=
            (size_t)count) {
        fclose(file);
        return 0;
    }

    return fclose(file) == 0;
}

int loadRecords(Student students[], int maximum)
{
    FILE *file = fopen(FILE_NAME, "rb");
    int count;

    if (file == NULL) {
        return 0;
    }

    if (fread(&count, sizeof(count), 1, file) != 1 ||
        count < 0 || count > maximum) {
        fclose(file);
        printf("Could not read the record file; starting with an empty list.\n");
        return 0;
    }

    if (count > 0 &&
        fread(students, sizeof(Student), (size_t)count, file) !=
            (size_t)count) {
        fclose(file);
        printf("Record file is incomplete; starting with an empty list.\n");
        return 0;
    }

    fclose(file);
    return count;
}
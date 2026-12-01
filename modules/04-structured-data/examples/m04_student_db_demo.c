#include "student_db.h"

#include <inttypes.h>
#include <stdio.h>

void printStudent(const Student *s) {
    if (s == NULL) {
        return;
    }
    printf("ID=%" PRIu32 ", Name=%s, Age=%" PRIu8 ", GPA=%.2f\n",
           s->id, s->name, s->age, (double)s->gpa);
}

int main(void) {
    StudentDb db;
    studentDbInit(&db);

    Student s1 = {.id = 1001U, .gpa = 18.75f, .age = 21U, .name = "Ali Rezaei"};
    Student s2 = {.id = 1002U, .gpa = 19.25f, .age = 22U, .name = "Sara Karimi"};
    Student s3 = {.id = 1003U, .gpa = 17.50f, .age = 20U, .name = "Nima Hosseini"};

    studentDbAdd(&db, &s1);
    studentDbAdd(&db, &s2);
    studentDbAdd(&db, &s3);

    printf("Total students: %zu\n", db.count);

    const Student *found = NULL;
    if (studentDbFindById(&db, 1002U, &found) == DB_OK) {
        printf("Found: ");
        printStudent(found);
    }

    float avgGpa = 0.0f;
    if (studentDbAverageGpa(&db, &avgGpa) == DB_OK) {
        printf("Average GPA: %.2f\n", (double)avgGpa);
    }

    if (studentDbRemoveById(&db, 1001U) == DB_OK) {
        printf("After removing 1001, total: %zu\n", db.count);
    }

    return 0;
}

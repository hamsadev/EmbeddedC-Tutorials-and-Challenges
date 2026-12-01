#include "../examples/student_db.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint8_t c;
    double d;
    int32_t i;
} NaiveLayout;

typedef struct {
    double d;
    int32_t i;
    uint8_t c;
} ReorderedLayout;

#pragma pack(push, 1)
typedef struct {
    uint8_t c;
    double d;
    int32_t i;
} PackedLayout;
#pragma pack(pop)

int main(void) {
    StudentDb db;
    studentDbInit(&db);
    assert(db.count == 0U);

    float avg = 0.0f;
    assert(studentDbAverageGpa(&db, &avg) == DB_ERR_INVALID_ARG);
    assert(studentDbAdd(NULL, NULL) == DB_ERR_NULL);

    Student invalidGpa = {.id = 1U, .gpa = 25.0f, .age = 20U, .name = "Test"};
    assert(studentDbAdd(&db, &invalidGpa) == DB_ERR_INVALID_ARG);

    Student s1 = {.id = 10U, .gpa = 18.0f, .age = 20U, .name = "Reza"};
    assert(studentDbAdd(&db, &s1) == DB_OK);
    assert(studentDbAdd(&db, &s1) == DB_ERR_DUPLICATE);

    for (uint32_t k = 11U; k < 10U + MAX_STUDENTS; k++) {
        Student extra = {.id = k, .gpa = 16.0f, .age = 21U, .name = "Member"};
        assert(studentDbAdd(&db, &extra) == DB_OK);
    }
    Student overflow = {.id = 999U, .gpa = 15.0f, .age = 21U, .name = "Overflow"};
    assert(studentDbAdd(&db, &overflow) == DB_ERR_FULL);

    const Student *found = NULL;
    assert(studentDbFindById(&db, 10U, &found) == DB_OK && found != NULL && found->id == 10U);
    assert(studentDbFindById(&db, 9999U, &found) == DB_ERR_NOT_FOUND && found == NULL);

    assert(studentDbRemoveById(&db, 10U) == DB_OK);
    assert(studentDbFindById(&db, 10U, &found) == DB_ERR_NOT_FOUND);
    assert(db.count == MAX_STUDENTS - 1U);

    assert(sizeof(NaiveLayout) == 24U);
    assert(sizeof(ReorderedLayout) == 16U);
    assert(sizeof(PackedLayout) == 13U);

    printf("Module 04 structured data & alignment tests passed.\n");
    return 0;
}

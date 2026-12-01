#ifndef STUDENT_DB_H
#define STUDENT_DB_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MAX_NAME_LEN 32U
#define MAX_STUDENTS 16U

typedef enum {
    DB_OK = 0,
    DB_ERR_NULL,
    DB_ERR_FULL,
    DB_ERR_NOT_FOUND,
    DB_ERR_DUPLICATE,
    DB_ERR_INVALID_ARG
} DbStatus;

typedef struct {
    uint32_t id;
    float gpa;
    uint8_t age;
    char name[MAX_NAME_LEN];
} Student;

typedef struct {
    Student records[MAX_STUDENTS];
    size_t count;
} StudentDb;

void studentDbInit(StudentDb *db);
DbStatus studentDbAdd(StudentDb *db, const Student *student);
DbStatus studentDbFindById(const StudentDb *db, uint32_t id, const Student **outStudent);
DbStatus studentDbRemoveById(StudentDb *db, uint32_t id);
DbStatus studentDbAverageGpa(const StudentDb *db, float *outAvgGpa);

#endif /* STUDENT_DB_H */

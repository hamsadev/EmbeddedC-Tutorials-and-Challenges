#include "student_db.h"

#include <string.h>

void studentDbInit(StudentDb *db) {
    if (db == NULL) {
        return;
    }
    memset(db, 0, sizeof(*db));
}

bool isValidStudent(const Student *student) {
    if (student == NULL || student->id == 0U) {
        return false;
    }
    if (student->gpa < 0.0f || student->gpa > 20.0f) {
        return false;
    }
    if (student->name[0] == '\0') {
        return false;
    }
    return true;
}

DbStatus studentDbAdd(StudentDb *db, const Student *student) {
    if (db == NULL || student == NULL) {
        return DB_ERR_NULL;
    }
    if (!isValidStudent(student)) {
        return DB_ERR_INVALID_ARG;
    }
    if (db->count >= MAX_STUDENTS) {
        return DB_ERR_FULL;
    }
    for (size_t i = 0U; i < db->count; i++) {
        if (db->records[i].id == student->id) {
            return DB_ERR_DUPLICATE;
        }
    }

    db->records[db->count] = *student;
    db->records[db->count].name[MAX_NAME_LEN - 1U] = '\0';
    db->count++;
    return DB_OK;
}

DbStatus studentDbFindById(const StudentDb *db, uint32_t id, const Student **outStudent) {
    if (db == NULL || outStudent == NULL) {
        return DB_ERR_NULL;
    }
    for (size_t i = 0U; i < db->count; i++) {
        if (db->records[i].id == id) {
            *outStudent = &db->records[i];
            return DB_OK;
        }
    }
    *outStudent = NULL;
    return DB_ERR_NOT_FOUND;
}

DbStatus studentDbRemoveById(StudentDb *db, uint32_t id) {
    if (db == NULL) {
        return DB_ERR_NULL;
    }
    for (size_t i = 0U; i < db->count; i++) {
        if (db->records[i].id == id) {
            for (size_t j = i; j + 1U < db->count; j++) {
                db->records[j] = db->records[j + 1U];
            }
            db->count--;
            memset(&db->records[db->count], 0, sizeof(Student));
            return DB_OK;
        }
    }
    return DB_ERR_NOT_FOUND;
}

DbStatus studentDbAverageGpa(const StudentDb *db, float *outAvgGpa) {
    if (db == NULL || outAvgGpa == NULL) {
        return DB_ERR_NULL;
    }
    if (db->count == 0U) {
        return DB_ERR_INVALID_ARG;
    }
    double sum = 0.0;
    for (size_t i = 0U; i < db->count; i++) {
        sum += (double)db->records[i].gpa;
    }
    *outAvgGpa = (float)(sum / (double)db->count);
    return DB_OK;
}

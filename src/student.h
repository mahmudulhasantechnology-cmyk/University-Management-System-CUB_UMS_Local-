#ifndef STUDENT_H
#define STUDENT_H

#define DB_PATH "data/students.dat"

typedef struct {
    int   id;
    char  name[50];
    char  dept[30];
    int   semester;
    float cgpa;
    int   active;      /* 1 = exists, 0 = deleted */
} Student;

int student_add(const Student *s);               /* 0 ok, -1 duplicate id, -2 file error */
int student_find(int id, Student *out);          /* 1 found, 0 not found */
int student_get_all(Student *out, int max);      /* returns number of students */
int student_update(const Student *s);            /* 1 updated, 0 not found */
int student_delete(int id);                      /* 1 deleted, 0 not found */

#endif
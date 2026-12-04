#include <stdio.h>
#include <string.h>
#include "student.h"

int student_find(int id, Student *out) {
    FILE *f = fopen(DB_PATH, "rb");
    if (!f) return 0;
    Student s;
    while (fread(&s, sizeof(Student), 1, f) == 1) {
        if (s.active && s.id == id) {
            if (out) *out = s;
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

int student_add(const Student *s) {
    if (student_find(s->id, NULL)) return -1;
    FILE *f = fopen(DB_PATH, "ab");
    if (!f) return -2;
    Student t = *s;
    t.active = 1;
    fwrite(&t, sizeof(Student), 1, f);
    fclose(f);
    return 0;
}

int student_get_all(Student *out, int max) {
    FILE *f = fopen(DB_PATH, "rb");
    if (!f) return 0;
    Student s;
    int n = 0;
    while (n < max && fread(&s, sizeof(Student), 1, f) == 1) {
        if (s.active) out[n++] = s;
    }
    fclose(f);
    return n;
}

int student_update(const Student *s) {
    FILE *f = fopen(DB_PATH, "rb+");
    if (!f) return 0;
    Student t;
    while (fread(&t, sizeof(Student), 1, f) == 1) {
        if (t.active && t.id == s->id) {
            Student u = *s;
            u.active = 1;
            fseek(f, -(long)sizeof(Student), SEEK_CUR);
            fwrite(&u, sizeof(Student), 1, f);
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

int student_delete(int id) {
    FILE *f = fopen(DB_PATH, "rb+");
    if (!f) return 0;
    Student t;
    while (fread(&t, sizeof(Student), 1, f) == 1) {
        if (t.active && t.id == id) {
            t.active = 0;
            fseek(f, -(long)sizeof(Student), SEEK_CUR);
            fwrite(&t, sizeof(Student), 1, f);
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}
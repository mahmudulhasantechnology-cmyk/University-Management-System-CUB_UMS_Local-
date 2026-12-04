#include <string.h>
#include <stdlib.h>
#include "auth.h"
#include "student.h"

int auth_login(const char *username, const char *password) {
    if (!username || !password) return ROLE_NONE;

    /* Admin: hardcoded */
    if (strcmp(username, "admin") == 0 && strcmp(password, "admin123") == 0)
        return ROLE_ADMIN;

    /* Student: username = ID, password = ID */
    int id = atoi(username);
    if (id > 0 && strcmp(username, password) == 0 && student_find(id, NULL))
        return ROLE_STUDENT;

    return ROLE_NONE;
}
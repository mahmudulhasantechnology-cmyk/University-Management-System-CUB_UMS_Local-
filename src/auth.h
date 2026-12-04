#ifndef AUTH_H
#define AUTH_H

#define ROLE_NONE    0
#define ROLE_ADMIN   1
#define ROLE_STUDENT 2

/* Returns ROLE_ADMIN, ROLE_STUDENT, or ROLE_NONE */
int auth_login(const char *username, const char *password);

#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "civetweb.h"
#include "student.h"
#include "auth.h"
#include "academic.h"

#define BODY_MAX     4096
#define MAX_STUDENTS 2000
#define MAX_SUBJECTS 30

/* ---------- helpers ---------- */

static void send_json(struct mg_connection *conn, int status, const char *body) {
    int len = (int)strlen(body);
    mg_printf(conn,
        "HTTP/1.1 %d %s\r\nContent-Type: application/json\r\n"
        "Content-Length: %d\r\nConnection: close\r\n\r\n",
        status, status == 200 ? "OK" : "Error", len);
    mg_write(conn, body, len);
}

static void send_error(struct mg_connection *conn, const char *msg) {
    char buf[256];
    snprintf(buf, sizeof buf, "{\"ok\":false,\"error\":\"%s\"}", msg);
    send_json(conn, 400, buf);
}

static void send_ok(struct mg_connection *conn) {
    send_json(conn, 200, "{\"ok\":true}");
}

static int is_post(struct mg_connection *conn) {
    return strcmp(mg_get_request_info(conn)->request_method, "POST") == 0;
}

static void read_body(struct mg_connection *conn, char *buf, int size) {
    int total = 0, r;
    while (total < size - 1 && (r = mg_read(conn, buf + total, size - 1 - total)) > 0)
        total += r;
    buf[total] = 0;
}

static void get_field(const char *body, const char *name, char *dst, size_t n) {
    if (mg_get_var(body, strlen(body), name, dst, n) < 0) dst[0] = 0;
}

static void json_escape(const char *src, char *dst, size_t n) {
    size_t j = 0;
    for (size_t i = 0; src[i] && j + 2 < n; i++) {
        char c = src[i];
        if (c == '"' || c == '\\') { dst[j++] = '\\'; dst[j++] = c; }
        else if ((unsigned char)c < 32) dst[j++] = ' ';
        else dst[j++] = c;
    }
    dst[j] = 0;
}

/* Returns NULL if ok, or an error message */
static const char *parse_student(const char *body, Student *s) {
    char buf[64];
    memset(s, 0, sizeof *s);
    get_field(body, "id", buf, sizeof buf);       s->id = atoi(buf);
    get_field(body, "name", s->name, sizeof s->name);
    get_field(body, "dept", s->dept, sizeof s->dept);
    get_field(body, "semester", buf, sizeof buf); s->semester = atoi(buf);
    get_field(body, "cgpa", buf, sizeof buf);     s->cgpa = (float)atof(buf);

    if (s->id <= 0)                          return "Invalid ID";
    if (s->name[0] == 0)                     return "Name is required";
    if (s->semester < 1 || s->semester > 12) return "Semester must be 1-12";
    if (s->cgpa < 0 || s->cgpa > 4)          return "CGPA must be 0-4";
    return NULL;
}

/* ---------- route handlers ---------- */

static int h_login(struct mg_connection *conn, void *cb) {
    (void)cb;
    if (!is_post(conn)) { send_error(conn, "POST required"); return 400; }
    char body[BODY_MAX], user[64], pass[64];
    read_body(conn, body, sizeof body);
    get_field(body, "username", user, sizeof user);
    get_field(body, "password", pass, sizeof pass);

    int role = auth_login(user, pass);
    if (role == ROLE_ADMIN)
        send_json(conn, 200, "{\"ok\":true,\"role\":\"admin\"}");
    else if (role == ROLE_STUDENT)
        send_json(conn,
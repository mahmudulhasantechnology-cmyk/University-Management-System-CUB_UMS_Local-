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
        send_json(conn, 200, "{\"ok\":true,\"role\":\"student\"}");
    else
        send_error(conn, "Wrong username or password");
    return 200;
}

static int h_students(struct mg_connection *conn, void *cb) {
    (void)cb;
    if (is_post(conn)) {                       /* add student */
        char body[BODY_MAX];
        Student s;
        read_body(conn, body, sizeof body);
        const char *err = parse_student(body, &s);
        if (err) { send_error(conn, err); return 400; }
        int r = student_add(&s);
        if (r == -1)      send_error(conn, "Student ID already exists");
        else if (r < 0)   send_error(conn, "Could not write to file");
        else              send_ok(conn);
        return 200;
    }

    /* GET: list all */
    static Student all[MAX_STUDENTS];
    int n = student_get_all(all, MAX_STUDENTS);
    size_t cap = (size_t)n * 320 + 8, pos = 0;
    char *out = malloc(cap);
    if (!out) { send_error(conn, "Out of memory"); return 500; }

    out[pos++] = '[';
    for (int i = 0; i < n; i++) {
        char en[128], ed[64];
        json_escape(all[i].name, en, sizeof en);
        json_escape(all[i].dept, ed, sizeof ed);
        if (i) out[pos++] = ',';
        pos += snprintf(out + pos, cap - pos,
            "{\"id\":%d,\"name\":\"%s\",\"dept\":\"%s\",\"semester\":%d,\"cgpa\":%.2f}",
            all[i].id, en, ed, all[i].semester, all[i].cgpa);
    }
    out[pos++] = ']';
    out[pos] = 0;
    send_json(conn, 200, out);
    free(out);
    return 200;
}

static int h_update(struct mg_connection *conn, void *cb) {
    (void)cb;
    if (!is_post(conn)) { send_error(conn, "POST required"); return 400; }
    char body[BODY_MAX];
    Student s;
    read_body(conn, body, sizeof body);
    const char *err = parse_student(body, &s);
    if (err) { send_error(conn, err); return 400; }
    if (student_update(&s)) send_ok(conn);
    else send_error(conn, "Student not found");
    return 200;
}

static int h_delete(struct mg_connection *conn, void *cb) {
    (void)cb;
    if (!is_post(conn)) { send_error(conn, "POST required"); return 400; }
    char body[BODY_MAX], buf[32];
    read_body(conn, body, sizeof body);
    get_field(body, "id", buf, sizeof buf);
    if (student_delete(atoi(buf))) send_ok(conn);
    else send_error(conn, "Student not found");
    return 200;
}

/* marks=80,70,65&credits=3,3,3 */
static int h_cgpa(struct mg_connection *conn, void *cb) {
    (void)cb;
    if (!is_post(conn)) { send_error(conn, "POST required"); return 400; }
    char body[BODY_MAX], ms[1024], cs[1024];
    float marks[MAX_SUBJECTS], credits[MAX_SUBJECTS];
    read_body(conn, body, sizeof body);
    get_field(body, "marks", ms, sizeof ms);
    get_field(body, "credits", cs, sizeof cs);

    int nm = 0, nc = 0;
    for (char *t = strtok(ms, ","); t && nm < MAX_SUBJECTS; t = strtok(NULL, ","))
        marks[nm++] = (float)atof(t);
    for (char *t = strtok(cs, ","); t && nc < MAX_SUBJECTS; t = strtok(NULL, ","))
        credits[nc++] = (float)atof(t);

    if (nm == 0 || nm != nc) { send_error(conn, "Marks and credits must match"); return 400; }

    char out[64];
    snprintf(out, sizeof out, "{\"ok\":true,\"cgpa\":%.2f}", calculate_cgpa(marks, credits, nm));
    send_json(conn, 200, out);
    return 200;
}

/* ---------- main ---------- */

int main(void) {
    const char *port = getenv("PORT");
    if (!port) port = "8080";

    const char *opts[] = {"document_root", "web", "listening_ports", port, NULL};
    struct mg_context *ctx = mg_start(NULL, NULL, opts);
    if (!ctx) { printf("Server failed to start\n"); return 1; }

    mg_set_request_handler(ctx, "/api/login",          h_login,    NULL);
    mg_set_request_handler(ctx, "/api/students",       h_students, NULL);
    mg_set_request_handler(ctx, "/api/student_update", h_update,   NULL);
    mg_set_request_handler(ctx, "/api/student_delete", h_delete,   NULL);
    mg_set_request_handler(ctx, "/api/cgpa",           h_cgpa,     NULL);

    printf("CUB UMS running on port %s\n", port);
    fflush(stdout);

    if (getenv("PORT")) {
        for (;;) sleep(3600);      /* hosted: run until stopped */
    } else {
        printf("Press Enter to stop.\n");
        getchar();                 /* local: press Enter to stop */
    }
    mg_stop(ctx);
    return 0;
}
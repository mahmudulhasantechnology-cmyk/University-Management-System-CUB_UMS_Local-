#include "academic.h"

float grade_point(float marks) {
    if (marks >= 80) return 4.00f;
    if (marks >= 75) return 3.75f;
    if (marks >= 70) return 3.50f;
    if (marks >= 65) return 3.25f;
    if (marks >= 60) return 3.00f;
    if (marks >= 55) return 2.75f;
    if (marks >= 50) return 2.50f;
    if (marks >= 45) return 2.25f;
    if (marks >= 40) return 2.00f;
    return 0.00f;
}

float calculate_cgpa(const float *marks, const float *credits, int n) {
    float points = 0, total = 0;
    for (int i = 0; i < n; i++) {
        points += grade_point(marks[i]) * credits[i];
        total  += credits[i];
    }
    return total > 0 ? points / total : 0.0f;
}
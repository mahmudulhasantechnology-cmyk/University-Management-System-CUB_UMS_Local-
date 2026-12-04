#ifndef ACADEMIC_H
#define ACADEMIC_H

float grade_point(float marks);

/* CGPA = sum(gradepoint * credit) / sum(credit). Returns 0 if no credits. */
float calculate_cgpa(const float *marks, const float *credits, int n);

#endif
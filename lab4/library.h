#ifndef LIBRARY_H
#define LIBRARY_H

float sin_integral(float a, float b, float e);
int gcd(int a, int b);

typedef float sin_integral_func(float a, float b, float e);
typedef int gcd_func(int a, int b);

#endif

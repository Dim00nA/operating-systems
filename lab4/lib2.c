#include <math.h>
#include "library.h"

float sin_integral(float a, float b, float e) {
    double result = 0.0;

    for (double x = a; x < b; x += e) {
        double right = fmin(x + e, b);
        result += (sin(x) + sin(right)) / 2.0 * (right - x);
    }

    return (float)result;
}

int gcd(int a, int b) {
    for (int divisor = a < b ? a : b; divisor > 0; --divisor) {
        if (a % divisor == 0 && b % divisor == 0) {
            return divisor;
        }
    }

    return 1;
}

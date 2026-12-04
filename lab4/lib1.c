#include <math.h>
#include "library.h"

float sin_integral(float a, float b, float e) {
    double result = 0.0;

    for (double x = a; x < b; x += e) {
        double right = fmin(x + e, b);
        result += sin((x + right) / 2.0) * (right - x);
    }

    return (float)result;
}

int gcd(int a, int b) {
    while (b != 0) {
        int remainder = a % b;
        a = b;
        b = remainder;
    }

    return a;
}

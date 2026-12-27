#define LAB_EXPORTS
#include "contracts.h"
#include <math.h>

float sin_integral(float a, float b, float e) {
    if (e <= 0.0f || a == b) {
        return 0.0f;
    } 

    int sign = 1;
    if (a > b) {
        float tmp = a;
        a = b;
        b = tmp;
        sign = -1;
    }

    float sum = 0.0f;
    for (float x = a; x < b; x += e) {
        float step;
        if (x + e > b) {
            step = b - x;
        } else {
            step = e;
        }
        sum += sinf(x) * step;
    }
    return sign * sum;
}

float area(float a, float b) {
    return a * b;
}

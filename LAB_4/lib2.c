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
    for (float x = a; x < b; ) {
        float next;
        if (x + e > b) {
            next = b;
        } else {
            next = x + e;
        }
        sum += 0.5f * (sinf(x) + sinf(next)) * (next - x);
        x = next;
    }
    return sign * sum;
}

float area(float a, float b) {
    return 0.5f * a * b;
}

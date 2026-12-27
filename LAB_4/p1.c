#include <stdio.h>
#include "contracts.h"

int main(void) {
    int cmd;
    
    while (scanf("%d", &cmd) == 1) {
        if (cmd == 1) {
            float a, b, e;
            if (scanf("%f %f %f", &a, &b, &e) == 3) {
                printf("%f\n", sin_integral(a, b, e));
            }
        } else if (cmd == 2) {
            float a, b;
            if (scanf("%f %f", &a, &b) == 2) {
                printf("%f\n", area(a, b));
            }
        }
    }


    return 0;
}

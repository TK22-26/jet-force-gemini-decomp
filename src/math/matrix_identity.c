#include "math/math.h"

void matrixID(MatrixStorage *m) {
    m->cells[0][0].value = 1.0f;
    m->cells[0][1].bits = 0;
    m->cells[0][2].bits = 0;
    m->cells[0][3].bits = 0;
    m->cells[1][0].bits = 0;
    m->cells[1][1].value = 1.0f;
    m->cells[1][2].bits = 0;
    m->cells[1][3].bits = 0;
    m->cells[2][0].bits = 0;
    m->cells[2][1].bits = 0;
    m->cells[2][2].value = 1.0f;
    m->cells[2][3].bits = 0;
    m->cells[3][0].bits = 0;
    m->cells[3][1].bits = 0;
    m->cells[3][2].bits = 0;
    m->cells[3][3].value = 1.0f;
}

/* Each step rounds separately, including each division for negative powers. */
float Powerf(float base, int exp) {
    float result = 1.0f;

    if (exp != 0) {
        if (exp > 0) {
            for (;;) {
                exp--;
                result *= base;
                if (exp == 0) {
                    break;
                }
            }
        } else {
            for (;;) {
                exp++;
                result /= base;
                if (exp == 0) {
                    break;
                }
            }
        }
    }

    /* Returning through base after this swap lets IDO keep result in f0
     * across both loops. The assembler eliminates the exchange. */
    do {
        float input = base;
        base = result;
        result = input;
    } while (0);
    return base;
}

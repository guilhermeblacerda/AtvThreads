#include "mandelbrot.h"


double map_to_real(int x, int width) {
    double real_min = -2.0;
    double real_max = 1.0;
    return real_min + (x * (real_max - real_min)) / (width - 1);
}

double map_to_imag(int y, int height) {
    double imag_min = -1.5;
    double imag_max = 1.5;
    return imag_min + (y * (imag_max - imag_min)) / (height - 1);
}
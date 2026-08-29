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

int mandelbrot_pixel(double real, double imag, int max_iter) {
    double z_real = 0.0;
    double z_imag = 0.0;
    int iter = 0;
    
    while (iter < max_iter) {
        double z_real2 = z_real * z_real - z_imag * z_imag + real;
        double z_imag2 = 2.0 * z_real * z_imag + imag;
        
        if (z_real2 * z_real2 + z_imag2 * z_imag2 > 4.0) {
            break;
        }
        
        z_real = z_real2;
        z_imag = z_imag2;
        iter++;
    }
    return iter;
}

void write_pgm(const char* filename, unsigned char* data, int width, int height) {
    FILE* file = fopen(filename, "w");
    if (!file) {
        fprintf(stderr, "Erro ao abrir arquivo: %s\n", filename);
        return;
    }
    
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            fprintf(file, "%d", data[y * width + x]);
            if (x < width - 1) fprintf(file, " ");
        }
        fprintf(file, "\n");
    }
    
    fclose(file);
}

double get_time() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}
#ifndef MANDELBROT_H
#define MANDELBROT_H

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <pthread.h>
#include <omp.h>
#include <string.h>
#include <unistd.h>

typedef struct {
    int width;
    int height;
    int max_iterations;
    int num_threads;
    char login[10];
} Config;

typedef struct {
    int thread_id;
    int inicio_linha;
    int fim_linha;
    Config config;
    unsigned char* image;
} ThreadData;

double map_to_real(int x, int width);
double map_to_imag(int y, int height);
int mandelbrot_pixel(double real, double imag, int max_iter);
void write_pgm(const char* filename, unsigned char* data, int width, int height);
double get_time();
void calcular_serial(Config config);
void calcular_openmp(Config config);

void calcular_pthreads1(Config config);
void calcular_pthreads2(Config config);


#endif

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

void calcular_serial(Config config) {
    unsigned char* image = (unsigned char*)malloc(config.width * config.height * sizeof(unsigned char));
    if (!image) {
        fprintf(stderr, "Erro ao alocar memória para imagem serial\n");
        return;
    }
    
    for (int y = 0; y < config.height; y++) {
        for (int x = 0; x < config.width; x++) {
            double real = map_to_real(x, config.width);
            double imag = map_to_imag(y, config.height);
            int iter = mandelbrot_pixel(real, imag, config.max_iterations);
            image[y * config.width + x] = (unsigned char)((iter * 255) / config.max_iterations);
        }
    }
    
    char filename[100];
    snprintf(filename, sizeof(filename), "mandelbrot_%s_serial.pgm", config.login);
    write_pgm(filename, image, config.width, config.height);
    
    free(image);
}

void calcular_openmp(Config config) {
    unsigned char* image = (unsigned char*)malloc(config.width * config.height * sizeof(unsigned char));
    if (!image) {
        fprintf(stderr, "Erro ao alocar memória para imagem OpenMP\n");
        return;
    }
    
    #pragma omp parallel for collapse(2) num_threads(config.num_threads)
    for (int y = 0; y < config.height; y++) {
        for (int x = 0; x < config.width; x++) {
            double real = map_to_real(x, config.width);
            double imag = map_to_imag(y, config.height);
            int iter = mandelbrot_pixel(real, imag, config.max_iterations);
            image[y * config.width + x] = (unsigned char)((iter * 255) / config.max_iterations);
        }
    }
    
    char filename[100];
    snprintf(filename, sizeof(filename), "mandelbrot_%s_openmp.pgm", config.login);
    write_pgm(filename, image, config.width, config.height);
    
    free(image);
}

void* pthreads_worker1(void* arg) {
    ThreadData* data = (ThreadData*)arg;
    
    for (int y = data->inicio_linha; y < data->fim_linha; y++) {
        for (int x = 0; x < data->config.width; x++) {
            double real = map_to_real(x, data->config.width);
            double imag = map_to_imag(y, data->config.height);
            int iter = mandelbrot_pixel(real, imag, data->config.max_iterations);
            data->image[y * data->config.width + x] = 
                (unsigned char)((iter * 255) / data->config.max_iterations);
        }
    }
    
    return NULL;
}

void calcular_pthreads1(Config config) {
    unsigned char* image = (unsigned char*)malloc(config.width * config.height * sizeof(unsigned char));
    if (!image) {
        fprintf(stderr, "Erro ao alocar memória para imagem Pthreads1\n");
        return;
    }
    
    pthread_t* threads = (pthread_t*)malloc(config.num_threads * sizeof(pthread_t));
    ThreadData* thread_data = (ThreadData*)malloc(config.num_threads * sizeof(ThreadData));
    
    if (!threads || !thread_data) {
        fprintf(stderr, "Erro ao alocar memória para threads\n");
        free(image);
        return;
    }
    
    int linhas_por_thread = config.height / config.num_threads;
    int linhas_restantes = config.height % config.num_threads;
    int linha_atual = 0;
    
    for (int i = 0; i < config.num_threads; i++) {
        thread_data[i].thread_id = i;
        thread_data[i].inicio_linha = linha_atual;
        
        int linhas_extras = (i < linhas_restantes) ? 1 : 0;
        thread_data[i].fim_linha = linha_atual + linhas_por_thread + linhas_extras;
        
        thread_data[i].config = config;
        thread_data[i].image = image;
        
        linha_atual = thread_data[i].fim_linha;
        
        pthread_create(&threads[i], NULL, pthreads_worker1, &thread_data[i]);
    }
    
    for (int i = 0; i < config.num_threads; i++) {
        pthread_join(threads[i], NULL);
    }
    
    char filename[100];
    snprintf(filename, sizeof(filename), "mandelbrot_%s_pthreads1.pgm", config.login);
    write_pgm(filename, image, config.width, config.height);
    
    free(image);
    free(threads);
    free(thread_data);
}

void* pthreads_worker2(void* arg) {
    ThreadData* data = (ThreadData*)arg;
    int block_size = 8;
    
    for (int block_y = data->inicio_linha; block_y < data->fim_linha; block_y += block_size) {
        for (int block_x = 0; block_x < data->config.width; block_x += block_size) {
            for (int y = block_y; y < block_y + block_size && y < data->fim_linha; y++) {
                for (int x = block_x; x < block_x + block_size && x < data->config.width; x++) {
                    double real = map_to_real(x, data->config.width);
                    double imag = map_to_imag(y, data->config.height);
                    int iter = mandelbrot_pixel(real, imag, data->config.max_iterations);
                    data->image[y * data->config.width + x] = 
                        (unsigned char)((iter * 255) / data->config.max_iterations);
                }
            }
        }
    }
    
    return NULL;
}

void calcular_pthreads2(Config config) {
    unsigned char* image = (unsigned char*)malloc(config.width * config.height * sizeof(unsigned char));
    if (!image) {
        fprintf(stderr, "Erro ao alocar memória para imagem Pthreads2\n");
        return;
    }
    
    pthread_t* threads = (pthread_t*)malloc(config.num_threads * sizeof(pthread_t));
    ThreadData* thread_data = (ThreadData*)malloc(config.num_threads * sizeof(ThreadData));
    
    if (!threads || !thread_data) {
        fprintf(stderr, "Erro ao alocar memória para threads\n");
        free(image);
        return;
    }
    
    int linhas_por_thread = config.height / config.num_threads;
    int linhas_restantes = config.height % config.num_threads;
    int linha_atual = 0;
    
    for (int i = 0; i < config.num_threads; i++) {
        thread_data[i].thread_id = i;
        thread_data[i].inicio_linha = linha_atual;
        
        int linhas_extras = (i < linhas_restantes) ? 1 : 0;
        thread_data[i].fim_linha = linha_atual + linhas_por_thread + linhas_restantes;
        
        thread_data[i].config = config;
        thread_data[i].image = image;
        
        linha_atual = thread_data[i].fim_linha;
        
        pthread_create(&threads[i], NULL, pthreads_worker2, &thread_data[i]);
    }
    
    for (int i = 0; i < config.num_threads; i++) {
        pthread_join(threads[i], NULL);
    }
    
    char filename[100];
    snprintf(filename, sizeof(filename), "mandelbrot_%s_pthreads2.pgm", config.login);
    write_pgm(filename, image, config.width, config.height);
    
    free(image);
    free(threads);
    free(thread_data);
}

void abrir_arquivo_times(double serial_time, double openmp_time, 
                     double pthreads1_time, double pthreads2_time, Config config) {
    FILE* file = fopen("times.txt", "w");
    if (!file) {
        fprintf(stderr, "Erro ao abrir arquivo times.txt\n");
        return;
    }
    
    fprintf(file, "Serial: %.6f segundos\n", serial_time);
    fprintf(file, "OpenMP: %.6f segundos\n", openmp_time);
    fprintf(file, "Pthreads 1 (divisão por linhas): %.6f segundos\n", pthreads1_time);
    fprintf(file, "Pthreads 2 (divisão por blocos): %.6f segundos\n", pthreads2_time);
    
    fclose(file);
}

int main(int argc, char* argv[]) {
    if (argc != 5) {
        fprintf(stderr, "Uso: %s <largura> <altura> <max_iteracoes> <num_threads>\n", argv[0]);
        return 1;
    }
    
    Config config;
    config.width = atoi(argv[1]);
    config.height = atoi(argv[2]);
    config.max_iterations = atoi(argv[3]);
    config.num_threads = atoi(argv[4]);
    strcpy(config.login, "gbl2");
    
    if (config.width <= 0 || config.height <= 0 || 
        config.max_iterations <= 0 || config.num_threads <= 0) {
        fprintf(stderr, "Todos os argumentos devem ser positivos\n");
        return 1;
    }
    
    printf("Iniciando cálculos...\n");
    printf("Dimensões: %dx%d, Iterações: %d, Threads: %d\n",
           config.width, config.height, config.max_iterations, config.num_threads);
    
    double start_time = get_time();
    calculate_serial(config);
    double serial_time = get_time() - start_time;
    printf("Serial completado em %.6f segundos\n", serial_time);
    
    start_time = get_time();
    calculate_openmp(config);
    double openmp_time = get_time() - start_time;
    printf("OpenMP completado em %.6f segundos\n", openmp_time);
    
    start_time = get_time();
    calculate_pthreads1(config);
    double pthreads1_time = get_time() - start_time;
    printf("Pthreads 1 completado em %.6f segundos\n", pthreads1_time);
    
    start_time = get_time();
    calculate_pthreads2(config);
    double pthreads2_time = get_time() - start_time;
    printf("Pthreads 2 completado em %.6f segundos\n", pthreads2_time);
    
    write_times_file(serial_time, openmp_time, pthreads1_time, pthreads2_time, config);
    
    printf("Todos os cálculos concluídos!\n");
    printf("Arquivos gerados:\n");
    printf("- mandelbrot_%s_serial.pgm\n", config.login);
    printf("- mandelbrot_%s_openmp.pgm\n", config.login);
    printf("- mandelbrot_%s_pthreads1.pgm\n", config.login);
    printf("- mandelbrot_%s_pthreads2.pgm\n", config.login);
    printf("- times.txt\n");
    
    return 0;
}
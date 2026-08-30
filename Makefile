CC = gcc
CFLAGS = -Wall -O2 -fopenmp
LDFLAGS = -lm -lpthread -fopenmp
TARGET = mandelbrot
SRCS = mandelbrot.c
OBJS = $(SRCS:.c=.o)
LOGIN = gbl2

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c mandelbrot.h
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET) $(ARGS)
	rm -f $(TARGET) $(OBJS)


check: $(TARGET)
	@echo "Comparando arquivos PGM..."
	@cmp mandelbrot_$(LOGIN)_serial.pgm mandelbrot_$(LOGIN)_openmp.pgm && echo "OK: Serial = OpenMP" || echo "ERRO: Serial != OpenMP"
	@cmp mandelbrot_$(LOGIN)_serial.pgm mandelbrot_$(LOGIN)_pthreads1.pgm && echo "OK: Serial = Pthreads1" || echo "ERRO: Serial != Pthreads1"
	@cmp mandelbrot_$(LOGIN)_serial.pgm mandelbrot_$(LOGIN)_pthreads2.pgm && echo "OK: Serial = Pthreads2" || echo "ERRO: Serial != Pthreads2"
	@echo "Verificação completa!"

clean:
	rm -f $(OBJS) $(TARGET)
	rm -f *.pgm times.txt

.PHONY: all run test check clean
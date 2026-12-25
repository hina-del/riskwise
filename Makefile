all: engine serial
engine: engine.c risk.h
	mpicc -O2 engine.c -o engine -lm
serial: serial.c risk.h
	gcc -O2 serial.c -o serial -lm

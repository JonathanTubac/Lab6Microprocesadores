# Autor: Jonathan Tubac
# Curso: CC3086 - Programación de Microprocesadores
# Fecha: 07/09/2025
# Propósito: Compilar todas las prácticas del Laboratorio 6 (Pthreads)

CXX = g++
CXXFLAGS = -O2 -std=gnu++17 -Wall -Wextra -pthread

BIN = bin
SRC = $(wildcard src/*.cpp)
EXE = $(patsubst src/%.cpp,$(BIN)/%,$(SRC))

all: $(BIN) $(EXE)

$(BIN):
	mkdir -p $(BIN)

$(BIN)/%: src/%.cpp | $(BIN)
	$(CXX) $(CXXFLAGS) $< -o $@

clean:
	rm -rf $(BIN)

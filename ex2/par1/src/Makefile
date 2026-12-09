CXX = gcc
BFLAGS =
CFLAGS = -O2 -ftree-vectorize  -fvect-cost-model=dynamic -fno-math-errno -fno-trapping-math -ffinite-loops -fpredictive-commoning -ffinite-math-only -march=native -ffast-math  -flto  -fno-semantic-interposition -fvisibility=hidden -fdata-sections -ffunction-sections -lm -fopenmp
OBJ := $(shell find . -name '*.c')
TEST := *.md
DEBUG = -Og -g -fno-omit-frame-pointer -Wall -Wextra -pedantic -lm -fopenmp # -fsanitize=undefined,address
OUT = ../bin/main
CORES = ./cores/core.*

all: run
cr : clean run

build: $(OBJ)
	@echo "Linking..."
	$(CXX) $(BFLAGS) $(CFLAGS) $(OBJ) -o $(OUT) 
	

run: $(OBJ)
	@echo "Linking..."
	$(CXX) $(BFLAGS) $(CFLAGS) $(OBJ) -o $(OUT) 
	 $(OUT)

debug: $(OBJ)
	@echo "Compiling..."
	$(CXX) $(DEBUG) $(BFLAGS) $(OBJ) -o $(OUT)

dr:
	@echo "Compiling..."
	$(CXX) $(DEBUG) $(CFLAGS) $(INCLUDES) -o $(OUT)
	@$(OUT)

clean:
	@echo "Deleting..."
	@rm -f $(OUT) $(TEST) $(CORES)

CXX = gcc
BFLAGS =
CFLAGS = -O2 -ftree-vectorize  -fvect-cost-model=dynamic -fno-math-errno -fno-trapping-math -ffinite-loops -fpredictive-commoning -ffinite-math-only -march=native -ffast-math  -flto=auto  -fno-semantic-interposition -fvisibility=hidden -fdata-sections -ffunction-sections -lm -fopenmp  #-fopt-info-vec-missed
OBJ := $(shell find . -name '*.c')
TEST := *.md
DEBUG = -O1 -g -fno-omit-frame-pointer -Wuninitialized -Wall -Wextra -Wpedantic -Wshadow  -Wno-unused-result -Wcast-align -lm -fopenmp  -fsanitize=address,undefined,bounds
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

tracer: $(OBJ)
	$(CXX) $(BFLAGS) $(CFLAGS) -finstrument-functions -ldl -lpthread $(OBJ) -o $(OUT) 

dr:
	@echo "Compiling..."
	$(CXX) $(DEBUG) $(CFLAGS) $(INCLUDES) -o $(OUT)
	@$(OUT)

clean:
	@echo "Deleting..."
	@rm -f $(OUT) $(TEST) $(CORES)

# Makefile for GPU/CUDA QHash test
# Requires: CUDA toolkit with custatevec (cuQuantum)

# CUDA paths - adjust as needed
CUDA_PATH ?= /usr/local/cuda
CUQUANTUM_PATH ?= /usr/local/cuquantum

# Compilers
NVCC = $(CUDA_PATH)/bin/nvcc
CXX = g++

# Flags - adjust sm_120 if your GPU has different compute capability
NVCC_FLAGS = -std=c++20 -O3 -arch=sm_120
CXX_FLAGS = -std=c++20 -O3 -Wall -Wextra -I. -I$(CUDA_PATH)/include -I$(CUQUANTUM_PATH)/include

# Libraries
LIBS = -L$(CUDA_PATH)/lib64 -L$(CUQUANTUM_PATH)/lib64 -lcustatevec -lcudart

# Source files
CUDA_SRCS = qhash.cpp
CPP_SRCS = crypto/sha256.cpp test_qhash_gpu.cpp

# Object files
CUDA_OBJS = qhash.o
CPP_OBJS = crypto/sha256.o test_qhash_gpu.o

# Debug object
DEBUG_OBJ = debug_qhash_gpu.o
STEP_DEBUG_OBJ = step_debug_gpu.o

# Target
TARGET = test_qhash_gpu
DEBUG_TARGET = debug_qhash_gpu
STEP_DEBUG_TARGET = step_debug_gpu

all: $(TARGET) $(DEBUG_TARGET) $(STEP_DEBUG_TARGET)

# Compile CUDA/C++ files with nvcc
qhash.o: qhash.cpp qhash.h
	$(NVCC) $(NVCC_FLAGS) -I. -I$(CUDA_PATH)/include -I$(CUQUANTUM_PATH)/include -c $< -o $@

# Compile regular C++ files
crypto/sha256.o: crypto/sha256.cpp crypto/sha256.h
	$(CXX) $(CXX_FLAGS) -DDISABLE_OPTIMIZED_SHA256 -c $< -o $@

test_qhash_gpu.o: test_qhash_gpu.cpp qhash.h
	$(CXX) $(CXX_FLAGS) -c $< -o $@

# Link
$(TARGET): $(CUDA_OBJS) $(CPP_OBJS)
	$(NVCC) $(NVCC_FLAGS) -o $@ $^ $(LIBS)

$(DEBUG_TARGET): $(CUDA_OBJS) crypto/sha256.o $(DEBUG_OBJ)
	$(NVCC) $(NVCC_FLAGS) -o $@ $^ $(LIBS)

$(STEP_DEBUG_TARGET): crypto/sha256.o $(STEP_DEBUG_OBJ)
	$(NVCC) $(NVCC_FLAGS) -o $@ $^ $(LIBS)

debug_qhash_gpu.o: debug_qhash_gpu.cpp qhash.h
	$(CXX) $(CXX_FLAGS) -c $< -o $@

step_debug_gpu.o: step_debug_gpu.cpp
	$(NVCC) $(NVCC_FLAGS) -I. -I$(CUDA_PATH)/include -I$(CUQUANTUM_PATH)/include -c $< -o $@

clean:
	rm -f $(CUDA_OBJS) $(CPP_OBJS) $(DEBUG_OBJ) $(STEP_DEBUG_OBJ) $(TARGET) $(DEBUG_TARGET) $(STEP_DEBUG_TARGET)

.PHONY: all clean

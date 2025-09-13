# CUDA Compiler
NVCC = /usr/local/cuda/bin/nvcc

# Compiler flags for static library
NVCC_FLAGS = -Xcompiler -fPIC
TARGET = ../cuda/libvector_add.a

# Default target
all: $(TARGET)

# Build static library
$(TARGET): vector_add_kernel.o
	ar rcs $@ $<

vector_add_kernel.o: vector_add_kernel.cu
	$(NVCC) -c $(NVCC_FLAGS) -o $@ $<

# Clean
clean:
	rm -f $(TARGET) *.o

.PHONY: all clean
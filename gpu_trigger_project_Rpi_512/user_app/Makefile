CUDA_PATH ?= /usr/local/cuda
CXX = g++
CXXFLAGS = -I$(CUDA_PATH)/include -L$(CUDA_PATH)/lib64 -lcudart

all: user_app

user_app: user_app.cpp ../cuda/libvector_add.a
	$(CXX) -o $@ user_app.cpp $(CXXFLAGS) ../cuda/libvector_add.a

clean:
	rm -f user_app
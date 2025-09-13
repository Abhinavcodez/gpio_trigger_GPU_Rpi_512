#include <iostream>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <string>

const char* device_path = "/dev/gpio_trigger";
#define GPU_TRIGGER_IOCTL _IO('K', 1)

extern "C" void run_gpu_addition(int N);

int main() {
    std::string mode;
    std::cout << "Select mode:\n";
    std::cout << "1. CPU Mode\n2. GPU Mode\n3. Hybrid Mode\n";
    std::cin >> mode;

    int fd = -1;

    if (mode == "2" || mode == "3") {
        fd = open(device_path, O_RDWR);
        if (fd < 0) {
            std::cerr << "Error: Cannot open " << device_path << "\n";
            return 1;
        }

        if (ioctl(fd, GPU_TRIGGER_IOCTL) < 0) {
            std::cerr << "Error: IOCTL failed\n";
            close(fd);
            return 1;
        }
        std::cout << "IOCTL sent. Check dmesg for logs.\n";
    }

    if (mode == "1") {
        int N = 1000;
        long sum = 0;
        for (int i = 0; i < N; i++) sum += i;
        std::cout << "[CPU] sum = " << sum << "\n";
    } else if (mode == "2") {
        std::cout << "[GPU] Running CUDA...\n";
        run_gpu_addition(1<<20);
    } else if (mode == "3") {
        std::cout << "[Hybrid] CPU + GPU...\n";
        int N = 1000;
        long sum = 0;
        for (int i = 0; i < N; i++) sum += i;
        std::cout << "[CPU] sum = " << sum << "\n";
        run_gpu_addition(1<<20);
    }

    if (fd >= 0) close(fd);
    return 0;
}
#include "../include/Benchmark.h"
#include <cstddef>
#include <iostream>
#include <vector>

int main() {
    try {
        const std::vector<std::size_t> sizes = {1000, 10000, 100000, 500000};
        BenchmarkRunner runner(1, 15);
        runner.runAll(sizes, "results/benchmark_summary.csv", "results/benchmark_raw.csv");
    } catch (const std::exception& ex) {
        std::cerr << "Loi khi chay benchmark: " << ex.what() << "\n";
        return 1;
    }
    return 0;
}

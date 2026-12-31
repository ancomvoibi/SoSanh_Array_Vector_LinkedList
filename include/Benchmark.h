#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <cstddef>
#include <string>
#include <vector>

struct OperationStats {
    double meanUs = 0.0;
    double medianUs = 0.0;
};

struct InsertMetrics {
    OperationStats head;
    OperationStats middle;
    OperationStats tail;
};

struct EraseMetrics {
    OperationStats head;
    OperationStats middle;
    OperationStats tail;
};

struct SplitCostMetrics {
    OperationStats locateMiddle;
    OperationStats insertKnownMiddle;
    OperationStats eraseKnownMiddle;
};

struct AccessMetrics {
    OperationStats randomAccess;
};

struct TraversalMetrics {
    OperationStats sequential;
};

struct SearchMetrics {
    OperationStats found;
    OperationStats notFound;
};

struct MemoryMetrics {
    std::size_t payloadBytes = 0;
    std::size_t objectBytes = 0;
    std::size_t heapBytes = 0;
    std::size_t totalBytes = 0;
    std::size_t overheadBytes = 0;
    std::size_t capacityElements = 0;
    std::size_t reallocationCount = 0;
    double overheadPercent = 0.0;
};

struct RawSample {
    std::string structureName;
    std::size_t elementCount = 0;
    std::string operation;
    std::size_t runIndex = 0;
    double elapsedUs = 0.0;
};

struct StructureBenchmarkResult {
    std::string structureName;
    std::size_t elementCount = 0;
    InsertMetrics insert;
    EraseMetrics erase;
    SplitCostMetrics splitCost;
    AccessMetrics access;
    TraversalMetrics traversal;
    SearchMetrics search;
    MemoryMetrics memory;
};

class BenchmarkRunner {
public:
    explicit BenchmarkRunner(std::size_t warmupRuns = 1, std::size_t measuredRuns = 15);
    void runAll(const std::vector<std::size_t>& sizes,
                const std::string& summaryCsvPath = "results/benchmark_summary.csv",
                const std::string& rawCsvPath = "results/benchmark_raw.csv") const;

    static double computeMean(const std::vector<double>& samples);
    static double computeMedian(std::vector<double> samples);

private:
    std::size_t warmupRuns_;
    std::size_t measuredRuns_;

    static std::vector<int> generateDataset(std::size_t n);

    StructureBenchmarkResult benchmarkStaticArray(std::size_t n,
                                                  const std::vector<int>& dataset,
                                                  std::vector<RawSample>& rawSamples) const;
    StructureBenchmarkResult benchmarkDynamicArray(std::size_t n,
                                                   const std::vector<int>& dataset,
                                                   std::vector<RawSample>& rawSamples) const;
    StructureBenchmarkResult benchmarkVectorAdapter(std::size_t n,
                                                    const std::vector<int>& dataset,
                                                    std::vector<RawSample>& rawSamples) const;
    StructureBenchmarkResult benchmarkSinglyLinkedList(std::size_t n,
                                                       const std::vector<int>& dataset,
                                                       std::vector<RawSample>& rawSamples) const;

    static void printTables(const std::vector<StructureBenchmarkResult>& results,
                            const std::vector<std::size_t>& sizes);
    static void exportSummaryCsv(const std::vector<StructureBenchmarkResult>& results,
                                 const std::string& path);
    static void exportRawCsv(const std::vector<RawSample>& rawSamples,
                             const std::string& path);
};

#endif

#include "../include/Benchmark.h"
#include "../include/StaticArray.h"
#include "../include/DynamicArray.h"
#include "../include/VectorAdapter.h"
#include "../include/SinglyLinkedList.h"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace {
using Clock = std::chrono::steady_clock;

constexpr std::size_t kMaxStaticCapacity = 500005;
constexpr int kNewInsertValue = 2000001;
constexpr int kNotFoundValue = -1;
constexpr std::size_t kArrayAccessRepeats = 200000;
constexpr std::size_t kArrayLocateRepeats = 200000;
constexpr std::size_t kKnownOpRepeats = 100;

volatile long long g_sink = 0;
volatile std::size_t g_indexSalt = 0;

std::size_t listAccessRepeats(std::size_t n) {
    if (n <= 1000) return 200;
    if (n <= 10000) return 100;
    if (n <= 100000) return 30;
    return 10;
}

std::size_t arrayTraversalRepeats(std::size_t n) {
    if (n <= 1000) return 2000;
    if (n <= 10000) return 500;
    if (n <= 100000) return 50;
    return 20;
}

std::size_t listTraversalRepeats(std::size_t n) {
    if (n <= 1000) return 200;
    if (n <= 10000) return 50;
    if (n <= 100000) return 10;
    return 5;
}

template <typename SetupFn, typename OpFn>
std::vector<double> collectSamplesMicroseconds(std::size_t warmupRuns,
                                               std::size_t measuredRuns,
                                               double divisor,
                                               SetupFn&& setup,
                                               OpFn&& operation) {
    for (std::size_t w = 0; w < warmupRuns; ++w) {
        setup();
        operation();
    }

    std::vector<double> samples;
    samples.reserve(measuredRuns);

    for (std::size_t r = 0; r < measuredRuns; ++r) {
        setup();
        const auto start = Clock::now();
        operation();
        const auto end = Clock::now();
        const double elapsedUs =
            std::chrono::duration<double, std::micro>(end - start).count() / divisor;
        samples.push_back(elapsedUs);
    }

    return samples;
}

template <typename SetupFn, typename OpFn>
OperationStats measureStats(std::size_t warmupRuns,
                            std::size_t measuredRuns,
                            double divisor,
                            const std::string& structureName,
                            std::size_t n,
                            const std::string& operationName,
                            std::vector<RawSample>& rawSamples,
                            SetupFn&& setup,
                            OpFn&& operation) {
    const std::vector<double> samples = collectSamplesMicroseconds(
        warmupRuns,
        measuredRuns,
        divisor,
        std::forward<SetupFn>(setup),
        std::forward<OpFn>(operation));

    for (std::size_t i = 0; i < samples.size(); ++i) {
        rawSamples.push_back({structureName, n, operationName, i + 1, samples[i]});
    }

    return {
        BenchmarkRunner::computeMean(samples),
        BenchmarkRunner::computeMedian(samples)
    };
}

MemoryMetrics buildMemoryMetrics(std::size_t n,
                                 std::size_t objectBytes,
                                 std::size_t heapBytes,
                                 std::size_t capacityElements,
                                 std::size_t reallocationCount) {
    MemoryMetrics m;
    m.payloadBytes = n * sizeof(int);
    m.objectBytes = objectBytes;
    m.heapBytes = heapBytes;
    m.totalBytes = objectBytes + heapBytes;
    m.overheadBytes = (m.totalBytes >= m.payloadBytes) ? (m.totalBytes - m.payloadBytes) : 0;
    m.capacityElements = capacityElements;
    m.reallocationCount = reallocationCount;
    m.overheadPercent = (m.totalBytes > 0)
        ? (100.0 * static_cast<double>(m.overheadBytes) / static_cast<double>(m.totalBytes))
        : 0.0;
    return m;
}

void populateLinkedList(SinglyLinkedList<int>& list, const std::vector<int>& dataset) {
    list.clear();
    for (int value : dataset) {
        list.pushBack(value);
    }
}

void ensureParentDirectory(const std::string& filePath) {
    const std::filesystem::path parent = std::filesystem::path(filePath).parent_path();
    if (!parent.empty()) {
        std::error_code ec;
        std::filesystem::create_directories(parent, ec);
    }
}
}

BenchmarkRunner::BenchmarkRunner(std::size_t warmupRuns, std::size_t measuredRuns)
    : warmupRuns_(warmupRuns), measuredRuns_(measuredRuns) {}

std::vector<int> BenchmarkRunner::generateDataset(std::size_t n) {
    std::vector<int> data(n);
    for (std::size_t i = 0; i < n; ++i) {
        data[i] = static_cast<int>(i * 2 + 1);
    }
    std::mt19937 rng(42);
    std::shuffle(data.begin(), data.end(), rng);
    return data;
}

double BenchmarkRunner::computeMean(const std::vector<double>& samples) {
    if (samples.empty()) return 0.0;
    const double sum = std::accumulate(samples.begin(), samples.end(), 0.0);
    return sum / static_cast<double>(samples.size());
}

double BenchmarkRunner::computeMedian(std::vector<double> samples) {
    if (samples.empty()) return 0.0;
    std::sort(samples.begin(), samples.end());
    const std::size_t mid = samples.size() / 2;
    if (samples.size() % 2 == 0) {
        return (samples[mid - 1] + samples[mid]) / 2.0;
    }
    return samples[mid];
}

StructureBenchmarkResult BenchmarkRunner::benchmarkStaticArray(
    std::size_t n,
    const std::vector<int>& dataset,
    std::vector<RawSample>& rawSamples) const {
    if (n < 2 || n + 1 > kMaxStaticCapacity) {
        throw std::runtime_error("Kich thuoc StaticArray khong hop le");
    }

    auto base = std::make_unique<StaticArray<int, kMaxStaticCapacity>>();
    for (int value : dataset) {
        base->pushBack(value);
    }
    auto work = std::make_unique<StaticArray<int, kMaxStaticCapacity>>();

    const int existingTarget = dataset[n / 2];
    const std::size_t travRepeats = arrayTraversalRepeats(n);

    StructureBenchmarkResult res;
    res.structureName = "Static Array";
    res.elementCount = n;
    res.memory = buildMemoryMetrics(n, sizeof(*base), 0, base->capacity(), 0);

    res.insert.head = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "insert_head", rawSamples,
        [&]() { *work = *base; },
        [&]() { work->insert(0, kNewInsertValue); });

    res.insert.middle = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "insert_middle", rawSamples,
        [&]() { *work = *base; },
        [&]() { work->insert(n / 2, kNewInsertValue); });

    res.insert.tail = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "insert_tail", rawSamples,
        [&]() { *work = *base; },
        [&]() { work->insert(n, kNewInsertValue); });

    res.erase.head = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "erase_head", rawSamples,
        [&]() { *work = *base; },
        [&]() { work->erase(0); });

    res.erase.middle = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "erase_middle", rawSamples,
        [&]() { *work = *base; },
        [&]() { work->erase(n / 2); });

    res.erase.tail = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "erase_tail", rawSamples,
        [&]() { *work = *base; },
        [&]() { work->erase(n - 1); });

    res.splitCost.locateMiddle = measureStats(
        warmupRuns_, measuredRuns_, static_cast<double>(kArrayLocateRepeats),
        res.structureName, n, "locate_middle", rawSamples,
        []() {},
        [&]() {
            const std::size_t baseIdx = (n / 2 - 1) + g_indexSalt;
            long long localSum = 0;
            for (std::size_t k = 0; k < kArrayLocateRepeats; ++k) {
                const std::size_t idx = baseIdx + (k & 1);
                localSum += (*base)[idx];
            }
            g_sink += localSum;
        });
    res.splitCost.insertKnownMiddle = res.insert.middle;
    res.splitCost.eraseKnownMiddle = res.erase.middle;

    res.access.randomAccess = measureStats(
        warmupRuns_, measuredRuns_, static_cast<double>(kArrayAccessRepeats),
        res.structureName, n, "random_access", rawSamples,
        []() {},
        [&]() {
            long long localSum = 0;
            for (std::size_t k = 0; k < kArrayAccessRepeats; ++k) {
                const std::size_t idx = (k * 1315423911ULL) % n;
                localSum += base->at(idx);
            }
            g_sink += localSum;
        });

    res.traversal.sequential = measureStats(
        warmupRuns_, measuredRuns_, static_cast<double>(travRepeats),
        res.structureName, n, "sequential_traversal", rawSamples,
        []() {},
        [&]() {
            for (std::size_t r = 0; r < travRepeats; ++r) {
                long long localSum = 0;
                for (std::size_t i = 0; i < n; ++i) {
                    localSum += (*base)[i];
                }
                g_sink += localSum;
            }
        });

    res.search.found = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "search_found", rawSamples,
        []() {},
        [&]() { g_sink += base->search(existingTarget); });

    res.search.notFound = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "search_not_found", rawSamples,
        []() {},
        [&]() { g_sink += base->search(kNotFoundValue); });

    return res;
}

StructureBenchmarkResult BenchmarkRunner::benchmarkDynamicArray(
    std::size_t n,
    const std::vector<int>& dataset,
    std::vector<RawSample>& rawSamples) const {
    if (n < 2) {
        throw std::runtime_error("Kich thuoc DynamicArray khong hop le");
    }

    DynamicArray<int> base;
    std::size_t reallocCount = 0;
    std::size_t prevCapacity = base.capacity();
    for (int value : dataset) {
        base.pushBack(value);
        if (base.capacity() != prevCapacity) {
            ++reallocCount;
            prevCapacity = base.capacity();
        }
    }
    DynamicArray<int> work;

    const int existingTarget = dataset[n / 2];
    const std::size_t travRepeats = arrayTraversalRepeats(n);

    StructureBenchmarkResult res;
    res.structureName = "Dynamic Array";
    res.elementCount = n;
    res.memory = buildMemoryMetrics(
        n,
        sizeof(base),
        base.capacity() * sizeof(int),
        base.capacity(),
        reallocCount);

    res.insert.head = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "insert_head", rawSamples,
        [&]() { work = base; },
        [&]() { work.insert(0, kNewInsertValue); });

    res.insert.middle = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "insert_middle", rawSamples,
        [&]() { work = base; },
        [&]() { work.insert(n / 2, kNewInsertValue); });

    res.insert.tail = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "insert_tail", rawSamples,
        [&]() { work = base; },
        [&]() { work.insert(n, kNewInsertValue); });

    res.erase.head = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "erase_head", rawSamples,
        [&]() { work = base; },
        [&]() { work.erase(0); });

    res.erase.middle = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "erase_middle", rawSamples,
        [&]() { work = base; },
        [&]() { work.erase(n / 2); });

    res.erase.tail = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "erase_tail", rawSamples,
        [&]() { work = base; },
        [&]() { work.erase(n - 1); });

    res.splitCost.locateMiddle = measureStats(
        warmupRuns_, measuredRuns_, static_cast<double>(kArrayLocateRepeats),
        res.structureName, n, "locate_middle", rawSamples,
        []() {},
        [&]() {
            const std::size_t baseIdx = (n / 2 - 1) + g_indexSalt;
            long long localSum = 0;
            for (std::size_t k = 0; k < kArrayLocateRepeats; ++k) {
                const std::size_t idx = baseIdx + (k & 1);
                localSum += base[idx];
            }
            g_sink += localSum;
        });
    res.splitCost.insertKnownMiddle = res.insert.middle;
    res.splitCost.eraseKnownMiddle = res.erase.middle;

    res.access.randomAccess = measureStats(
        warmupRuns_, measuredRuns_, static_cast<double>(kArrayAccessRepeats),
        res.structureName, n, "random_access", rawSamples,
        []() {},
        [&]() {
            long long localSum = 0;
            for (std::size_t k = 0; k < kArrayAccessRepeats; ++k) {
                const std::size_t idx = (k * 1315423911ULL) % n;
                localSum += base.at(idx);
            }
            g_sink += localSum;
        });

    res.traversal.sequential = measureStats(
        warmupRuns_, measuredRuns_, static_cast<double>(travRepeats),
        res.structureName, n, "sequential_traversal", rawSamples,
        []() {},
        [&]() {
            for (std::size_t r = 0; r < travRepeats; ++r) {
                long long localSum = 0;
                for (std::size_t i = 0; i < n; ++i) {
                    localSum += base[i];
                }
                g_sink += localSum;
            }
        });

    res.search.found = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "search_found", rawSamples,
        []() {},
        [&]() { g_sink += base.search(existingTarget); });

    res.search.notFound = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "search_not_found", rawSamples,
        []() {},
        [&]() { g_sink += base.search(kNotFoundValue); });

    return res;
}

StructureBenchmarkResult BenchmarkRunner::benchmarkVectorAdapter(
    std::size_t n,
    const std::vector<int>& dataset,
    std::vector<RawSample>& rawSamples) const {
    if (n < 2) {
        throw std::runtime_error("Kich thuoc VectorAdapter khong hop le");
    }

    VectorAdapter<int> base;
    std::size_t reallocCount = 0;
    std::size_t prevCapacity = base.capacity();
    for (int value : dataset) {
        base.pushBack(value);
        if (base.capacity() != prevCapacity) {
            ++reallocCount;
            prevCapacity = base.capacity();
        }
    }
    VectorAdapter<int> work;

    const int existingTarget = dataset[n / 2];
    const std::size_t travRepeats = arrayTraversalRepeats(n);

    StructureBenchmarkResult res;
    res.structureName = "std::vector";
    res.elementCount = n;
    res.memory = buildMemoryMetrics(
        n,
        sizeof(base),
        base.capacity() * sizeof(int),
        base.capacity(),
        reallocCount);

    res.insert.head = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "insert_head", rawSamples,
        [&]() { work = base; },
        [&]() { work.insert(0, kNewInsertValue); });

    res.insert.middle = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "insert_middle", rawSamples,
        [&]() { work = base; },
        [&]() { work.insert(n / 2, kNewInsertValue); });

    res.insert.tail = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "insert_tail", rawSamples,
        [&]() { work = base; },
        [&]() { work.insert(n, kNewInsertValue); });

    res.erase.head = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "erase_head", rawSamples,
        [&]() { work = base; },
        [&]() { work.erase(0); });

    res.erase.middle = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "erase_middle", rawSamples,
        [&]() { work = base; },
        [&]() { work.erase(n / 2); });

    res.erase.tail = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "erase_tail", rawSamples,
        [&]() { work = base; },
        [&]() { work.erase(n - 1); });

    res.splitCost.locateMiddle = measureStats(
        warmupRuns_, measuredRuns_, static_cast<double>(kArrayLocateRepeats),
        res.structureName, n, "locate_middle", rawSamples,
        []() {},
        [&]() {
            const std::size_t baseIdx = (n / 2 - 1) + g_indexSalt;
            long long localSum = 0;
            for (std::size_t k = 0; k < kArrayLocateRepeats; ++k) {
                const std::size_t idx = baseIdx + (k & 1);
                localSum += base[idx];
            }
            g_sink += localSum;
        });
    res.splitCost.insertKnownMiddle = res.insert.middle;
    res.splitCost.eraseKnownMiddle = res.erase.middle;

    res.access.randomAccess = measureStats(
        warmupRuns_, measuredRuns_, static_cast<double>(kArrayAccessRepeats),
        res.structureName, n, "random_access", rawSamples,
        []() {},
        [&]() {
            long long localSum = 0;
            for (std::size_t k = 0; k < kArrayAccessRepeats; ++k) {
                const std::size_t idx = (k * 1315423911ULL) % n;
                localSum += base.at(idx);
            }
            g_sink += localSum;
        });

    res.traversal.sequential = measureStats(
        warmupRuns_, measuredRuns_, static_cast<double>(travRepeats),
        res.structureName, n, "sequential_traversal", rawSamples,
        []() {},
        [&]() {
            for (std::size_t r = 0; r < travRepeats; ++r) {
                long long localSum = 0;
                for (std::size_t i = 0; i < n; ++i) {
                    localSum += base[i];
                }
                g_sink += localSum;
            }
        });

    res.search.found = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "search_found", rawSamples,
        []() {},
        [&]() { g_sink += base.search(existingTarget); });

    res.search.notFound = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "search_not_found", rawSamples,
        []() {},
        [&]() { g_sink += base.search(kNotFoundValue); });

    return res;
}

StructureBenchmarkResult BenchmarkRunner::benchmarkSinglyLinkedList(
    std::size_t n,
    const std::vector<int>& dataset,
    std::vector<RawSample>& rawSamples) const {
    if (n < 2) {
        throw std::runtime_error("Kich thuoc SinglyLinkedList khong hop le");
    }

    SinglyLinkedList<int> list;
    const int existingTarget = dataset[n / 2];
    const std::size_t accessRepeats = listAccessRepeats(n);
    const std::size_t travRepeats = listTraversalRepeats(n);
    const std::size_t knownRepeats = std::min<std::size_t>(kKnownOpRepeats, n - n / 2);
    const std::size_t midPred = n / 2 - 1;
    SinglyLinkedList<int>::Node* cachedPrev = nullptr;

    StructureBenchmarkResult res;
    res.structureName = "Singly Linked List";
    res.elementCount = n;

    res.insert.head = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "insert_head", rawSamples,
        [&]() { populateLinkedList(list, dataset); },
        [&]() { list.insertAt(0, kNewInsertValue); });

    res.insert.middle = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "insert_middle", rawSamples,
        [&]() { populateLinkedList(list, dataset); },
        [&]() { list.insertAt(n / 2, kNewInsertValue); });

    res.insert.tail = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "insert_tail", rawSamples,
        [&]() { populateLinkedList(list, dataset); },
        [&]() { list.insertAt(n, kNewInsertValue); });

    res.erase.head = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "erase_head", rawSamples,
        [&]() { populateLinkedList(list, dataset); },
        [&]() { list.eraseAt(0); });

    res.erase.middle = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "erase_middle", rawSamples,
        [&]() { populateLinkedList(list, dataset); },
        [&]() { list.eraseAt(n / 2); });

    res.erase.tail = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "erase_tail", rawSamples,
        [&]() { populateLinkedList(list, dataset); },
        [&]() { list.eraseAt(n - 1); });

    populateLinkedList(list, dataset);
    res.memory = buildMemoryMetrics(
        n,
        sizeof(list),
        list.size() * SinglyLinkedList<int>::nodeSize(),
        list.size(),
        0);

    res.splitCost.locateMiddle = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "locate_middle", rawSamples,
        []() {},
        [&]() {
            const auto* node = list.nodeAt(midPred);
            if (node != nullptr) g_sink += node->data;
        });

    res.splitCost.insertKnownMiddle = measureStats(
        warmupRuns_, measuredRuns_, static_cast<double>(knownRepeats),
        res.structureName, n, "insert_known_middle", rawSamples,
        [&]() {
            populateLinkedList(list, dataset);
            cachedPrev = list.nodeAt(midPred);
        },
        [&]() {
            for (std::size_t k = 0; k < knownRepeats; ++k) {
                list.insertAfter(cachedPrev, kNewInsertValue);
            }
        });

    res.splitCost.eraseKnownMiddle = measureStats(
        warmupRuns_, measuredRuns_, static_cast<double>(knownRepeats),
        res.structureName, n, "erase_known_middle", rawSamples,
        [&]() {
            populateLinkedList(list, dataset);
            cachedPrev = list.nodeAt(midPred);
        },
        [&]() {
            for (std::size_t k = 0; k < knownRepeats; ++k) {
                list.eraseAfter(cachedPrev);
            }
        });

    populateLinkedList(list, dataset);

    res.access.randomAccess = measureStats(
        warmupRuns_, measuredRuns_, static_cast<double>(accessRepeats),
        res.structureName, n, "random_access", rawSamples,
        []() {},
        [&]() {
            long long localSum = 0;
            for (std::size_t k = 0; k < accessRepeats; ++k) {
                const std::size_t idx = (k * 1315423911ULL) % n;
                localSum += list.getAt(idx);
            }
            g_sink += localSum;
        });

    res.traversal.sequential = measureStats(
        warmupRuns_, measuredRuns_, static_cast<double>(travRepeats),
        res.structureName, n, "sequential_traversal", rawSamples,
        []() {},
        [&]() {
            for (std::size_t r = 0; r < travRepeats; ++r) {
                long long localSum = 0;
                for (const auto* cur = list.head(); cur != nullptr; cur = cur->next) {
                    localSum += cur->data;
                }
                g_sink += localSum;
            }
        });

    res.search.found = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "search_found", rawSamples,
        []() {},
        [&]() { g_sink += list.search(existingTarget); });

    res.search.notFound = measureStats(
        warmupRuns_, measuredRuns_, 1.0,
        res.structureName, n, "search_not_found", rawSamples,
        []() {},
        [&]() { g_sink += list.search(kNotFoundValue); });

    return res;
}

void BenchmarkRunner::runAll(const std::vector<std::size_t>& sizes,
                             const std::string& summaryCsvPath,
                             const std::string& rawCsvPath) const {
    std::vector<StructureBenchmarkResult> allResults;
    allResults.reserve(sizes.size() * 4);
    std::vector<RawSample> rawSamples;

    std::cout << "=== BAT DAU BENCHMARK (BANG IN MEDIAN - CSV CO MEAN, MEDIAN VA MAU THO) ===\n";
    std::cout << "Warm-up: " << warmupRuns_
              << " | So luot do: " << measuredRuns_
              << " | sizeof(int): " << sizeof(int)
              << " B | sizeof(Node): " << SinglyLinkedList<int>::nodeSize() << " B\n\n";

    for (std::size_t n : sizes) {
        std::cout << "Dang chay thu nghiem voi N = " << n << " phan tu...\n";
        const std::vector<int> dataset = generateDataset(n);

        allResults.push_back(benchmarkStaticArray(n, dataset, rawSamples));
        allResults.push_back(benchmarkDynamicArray(n, dataset, rawSamples));
        allResults.push_back(benchmarkVectorAdapter(n, dataset, rawSamples));
        allResults.push_back(benchmarkSinglyLinkedList(n, dataset, rawSamples));
    }

    std::cout << "\nHoan tat do dac. (Checksum: " << g_sink << ")\n\n";
    printTables(allResults, sizes);
    exportSummaryCsv(allResults, summaryCsvPath);
    exportRawCsv(rawSamples, rawCsvPath);
}

void BenchmarkRunner::printTables(const std::vector<StructureBenchmarkResult>& results,
                                  const std::vector<std::size_t>& sizes) {
    auto printHeader = [](const std::string& title) {
        std::cout << "====================================================================================================\n";
        std::cout << title << "\n";
        std::cout << "====================================================================================================\n";
    };

    std::cout << std::fixed << std::setprecision(3);

    printHeader("BANG 1: THOI GIAN CHEN PHAN TU (Median, Don vi: us)");
    std::cout << std::left << std::setw(22) << "Cau truc du lieu"
              << std::right << std::setw(12) << "Kich thuoc"
              << std::setw(16) << "Chen dau (us)"
              << std::setw(16) << "Chen giua (us)"
              << std::setw(16) << "Chen cuoi (us)" << "\n";
    for (std::size_t n : sizes) {
        for (const auto& r : results) {
            if (r.elementCount == n) {
                std::cout << std::left << std::setw(22) << r.structureName
                          << std::right << std::setw(12) << r.elementCount
                          << std::setw(16) << r.insert.head.medianUs
                          << std::setw(16) << r.insert.middle.medianUs
                          << std::setw(16) << r.insert.tail.medianUs << "\n";
            }
        }
        std::cout << "----------------------------------------------------------------------------------------------------\n";
    }

    printHeader("BANG 2: THOI GIAN XOA PHAN TU (Median, Don vi: us)");
    std::cout << std::left << std::setw(22) << "Cau truc du lieu"
              << std::right << std::setw(12) << "Kich thuoc"
              << std::setw(16) << "Xoa dau (us)"
              << std::setw(16) << "Xoa giua (us)"
              << std::setw(16) << "Xoa cuoi (us)" << "\n";
    for (std::size_t n : sizes) {
        for (const auto& r : results) {
            if (r.elementCount == n) {
                std::cout << std::left << std::setw(22) << r.structureName
                          << std::right << std::setw(12) << r.elementCount
                          << std::setw(16) << r.erase.head.medianUs
                          << std::setw(16) << r.erase.middle.medianUs
                          << std::setw(16) << r.erase.tail.medianUs << "\n";
            }
        }
        std::cout << "----------------------------------------------------------------------------------------------------\n";
    }

    std::cout << std::setprecision(4);

    printHeader("BANG 3: TRUY CAP NGAU NHIEN & DUYET TUAN TU (Median, Don vi: us)");
    std::cout << std::left << std::setw(22) << "Cau truc du lieu"
              << std::right << std::setw(12) << "Kich thuoc"
              << std::setw(22) << "Truy cap ngau nhien"
              << std::setw(22) << "Duyet tuan tu (N pt)" << "\n";
    for (std::size_t n : sizes) {
        for (const auto& r : results) {
            if (r.elementCount == n) {
                std::cout << std::left << std::setw(22) << r.structureName
                          << std::right << std::setw(12) << r.elementCount
                          << std::setw(22) << r.access.randomAccess.medianUs
                          << std::setw(22) << r.traversal.sequential.medianUs << "\n";
            }
        }
        std::cout << "----------------------------------------------------------------------------------------------------\n";
    }

    std::cout << std::setprecision(3);

    printHeader("BANG 4: THOI GIAN TIM KIEM TUYEN TINH (Median, Don vi: us)");
    std::cout << std::left << std::setw(22) << "Cau truc du lieu"
              << std::right << std::setw(12) << "Kich thuoc"
              << std::setw(18) << "Tim thay (us)"
              << std::setw(20) << "Khong tim thay (us)" << "\n";
    for (std::size_t n : sizes) {
        for (const auto& r : results) {
            if (r.elementCount == n) {
                std::cout << std::left << std::setw(22) << r.structureName
                          << std::right << std::setw(12) << r.elementCount
                          << std::setw(18) << r.search.found.medianUs
                          << std::setw(20) << r.search.notFound.medianUs << "\n";
            }
        }
        std::cout << "----------------------------------------------------------------------------------------------------\n";
    }

    std::cout << std::setprecision(4);

    printHeader("BANG 5: TACH CHI PHI TIM VI TRI & THAO TAC KHI BIET VI TRI N/2 (Median, Don vi: us)");
    std::cout << std::left << std::setw(22) << "Cau truc du lieu"
              << std::right << std::setw(12) << "Kich thuoc"
              << std::setw(18) << "Tim vi tri (us)"
              << std::setw(22) << "Chen biet vi tri (us)"
              << std::setw(22) << "Xoa biet vi tri (us)" << "\n";
    for (std::size_t n : sizes) {
        for (const auto& r : results) {
            if (r.elementCount == n) {
                std::cout << std::left << std::setw(22) << r.structureName
                          << std::right << std::setw(12) << r.elementCount
                          << std::setw(18) << r.splitCost.locateMiddle.medianUs
                          << std::setw(22) << r.splitCost.insertKnownMiddle.medianUs
                          << std::setw(22) << r.splitCost.eraseKnownMiddle.medianUs << "\n";
            }
        }
        std::cout << "----------------------------------------------------------------------------------------------------\n";
    }

    std::cout << std::setprecision(2);

    printHeader("BANG 6: BO NHO CAU TRUC & SO LAN CAP PHAT LAI (Don vi: byte)");
    std::cout << std::left << std::setw(20) << "Cau truc du lieu"
              << std::right << std::setw(9) << "N"
              << std::setw(10) << "Payload"
              << std::setw(10) << "Object"
              << std::setw(10) << "Heap"
              << std::setw(10) << "Total"
              << std::setw(10) << "Du(%)"
              << std::setw(10) << "Capacity"
              << std::setw(8) << "Realloc" << "\n";
    for (std::size_t n : sizes) {
        for (const auto& r : results) {
            if (r.elementCount == n) {
                std::cout << std::left << std::setw(20) << r.structureName
                          << std::right << std::setw(9) << r.elementCount
                          << std::setw(10) << r.memory.payloadBytes
                          << std::setw(10) << r.memory.objectBytes
                          << std::setw(10) << r.memory.heapBytes
                          << std::setw(10) << r.memory.totalBytes
                          << std::setw(10) << r.memory.overheadPercent
                          << std::setw(10) << r.memory.capacityElements
                          << std::setw(8) << r.memory.reallocationCount << "\n";
            }
        }
        std::cout << "----------------------------------------------------------------------------------------------------\n";
    }
}

void BenchmarkRunner::exportSummaryCsv(const std::vector<StructureBenchmarkResult>& results,
                                       const std::string& path) {
    ensureParentDirectory(path);
    std::ofstream out(path);
    if (!out.is_open()) {
        std::cerr << "Khong the ghi file CSV tong hop: " << path << "\n";
        return;
    }

    out << "structure,n,"
        << "insert_head_mean_us,insert_head_median_us,"
        << "insert_middle_mean_us,insert_middle_median_us,"
        << "insert_tail_mean_us,insert_tail_median_us,"
        << "erase_head_mean_us,erase_head_median_us,"
        << "erase_middle_mean_us,erase_middle_median_us,"
        << "erase_tail_mean_us,erase_tail_median_us,"
        << "locate_middle_mean_us,locate_middle_median_us,"
        << "insert_known_middle_mean_us,insert_known_middle_median_us,"
        << "erase_known_middle_mean_us,erase_known_middle_median_us,"
        << "random_access_mean_us,random_access_median_us,"
        << "traversal_mean_us,traversal_median_us,"
        << "search_found_mean_us,search_found_median_us,"
        << "search_not_found_mean_us,search_not_found_median_us,"
        << "payload_bytes,object_bytes,heap_bytes,total_bytes,overhead_bytes,"
        << "overhead_percent,capacity_elements,reallocation_count\n";

    out << std::fixed << std::setprecision(4);
    for (const auto& r : results) {
        out << r.structureName << "," << r.elementCount << ","
            << r.insert.head.meanUs << "," << r.insert.head.medianUs << ","
            << r.insert.middle.meanUs << "," << r.insert.middle.medianUs << ","
            << r.insert.tail.meanUs << "," << r.insert.tail.medianUs << ","
            << r.erase.head.meanUs << "," << r.erase.head.medianUs << ","
            << r.erase.middle.meanUs << "," << r.erase.middle.medianUs << ","
            << r.erase.tail.meanUs << "," << r.erase.tail.medianUs << ","
            << r.splitCost.locateMiddle.meanUs << "," << r.splitCost.locateMiddle.medianUs << ","
            << r.splitCost.insertKnownMiddle.meanUs << "," << r.splitCost.insertKnownMiddle.medianUs << ","
            << r.splitCost.eraseKnownMiddle.meanUs << "," << r.splitCost.eraseKnownMiddle.medianUs << ","
            << r.access.randomAccess.meanUs << "," << r.access.randomAccess.medianUs << ","
            << r.traversal.sequential.meanUs << "," << r.traversal.sequential.medianUs << ","
            << r.search.found.meanUs << "," << r.search.found.medianUs << ","
            << r.search.notFound.meanUs << "," << r.search.notFound.medianUs << ","
            << r.memory.payloadBytes << "," << r.memory.objectBytes << ","
            << r.memory.heapBytes << "," << r.memory.totalBytes << ","
            << r.memory.overheadBytes << "," << r.memory.overheadPercent << ","
            << r.memory.capacityElements << "," << r.memory.reallocationCount << "\n";
    }

    std::cout << "Da xuat CSV tong hop: " << path << "\n";
}

void BenchmarkRunner::exportRawCsv(const std::vector<RawSample>& rawSamples,
                                   const std::string& path) {
    ensureParentDirectory(path);
    std::ofstream out(path);
    if (!out.is_open()) {
        std::cerr << "Khong the ghi file CSV mau tho: " << path << "\n";
        return;
    }

    out << "structure,n,operation,run_index,elapsed_us\n";
    out << std::fixed << std::setprecision(4);
    for (const auto& s : rawSamples) {
        out << s.structureName << ","
            << s.elementCount << ","
            << s.operation << ","
            << s.runIndex << ","
            << s.elapsedUs << "\n";
    }

    std::cout << "Da xuat CSV mau tho: " << path << "\n";
}

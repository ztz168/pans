#include <atomic>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <latch>
#include <mutex>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "pans/mutex.h"

namespace {

// 需要比较的相同线程数。
constexpr std::size_t kRuns = 7;
constexpr std::array<std::size_t, 5> kThreadCounts = {1, 2, 4, 8, 10};

// 一个使用 std::atomic_flag 的简单自旋锁实现。
// 它与 pans::SpinLock（Linux 下基于 pthread_spinlock_t）做直接对比。
class AtomicSpinLock {
public:
    AtomicSpinLock() noexcept = default;

    AtomicSpinLock(const AtomicSpinLock&) = delete;
    AtomicSpinLock& operator=(const AtomicSpinLock&) = delete;

    void lock() noexcept {
        while (m_flag.test_and_set(std::memory_order_acquire)) {
            while (m_flag.test(std::memory_order_relaxed)) {
                cpu_relax();
            }
        }
    }

    void unlock() noexcept {
        m_flag.clear(std::memory_order_release);
    }

private:
    std::atomic_flag m_flag = ATOMIC_FLAG_INIT;
};

// 运行一次基准测试。
// 所有工作线程同时从 latch 起跑，对同一个计数器加锁并递增，
// 直到计数器达到 target；计时结束只统计这段并发加锁过程。
template <typename Mutex>
std::chrono::nanoseconds benchmarkMutex(
    std::size_t thread_count,
    std::uint64_t target) {
    Mutex mutex;
    std::uint64_t counter = 0;
    std::latch start_latch(thread_count);
    std::vector<std::thread> threads;
    threads.reserve(thread_count);

    const auto start = std::chrono::steady_clock::now();

    for (std::size_t i = 0; i < thread_count; ++i) {
        threads.emplace_back([&] {
            // 每个线程先到达起跑点，确保最后一次线程创建完成后再一起工作。
            start_latch.count_down();
            start_latch.wait();

            while (true) {
                std::lock_guard<Mutex> guard(mutex);
                if (counter >= target) {
                    break;
                }
                ++counter;
            }
        });
    }

    for (std::thread& thread : threads) {
        thread.join();
    }

    const auto end = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
}

// 对同一种锁重复测量若干次，并返回平均耗时。
template <typename Benchmark>
double averageNanoseconds(Benchmark&& benchmark) {
    long double total = 0.0L;
    for (std::size_t i = 0; i < kRuns; ++i) {
        total += static_cast<long double>(benchmark().count());
    }
    return static_cast<double>(total / kRuns);
}

void printResult(std::string_view name, double total_nanoseconds, std::uint64_t target) {
    const double nanoseconds_per_op = target == 0
        ? 0.0
        : total_nanoseconds / static_cast<double>(target);

    std::cout << std::left << std::setw(30) << name
              << std::right << std::setw(20) << total_nanoseconds << " ns\t"
              << std::setw(20) << nanoseconds_per_op << " ns/op"
              << std::endl;
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <target>\n";
        return EXIT_FAILURE;
    }

    std::uint64_t target = 0;
    try {
        target = std::stoull(argv[1]);
    } catch (const std::exception&) {
        std::cerr << "Invalid target: " << argv[1] << "\n";
        return EXIT_FAILURE;
    }

    std::cout << std::fixed << std::setprecision(2)
              << "Target: " << target << "\n"
              << "Runs per lock: " << kRuns << "\n";

    for (const std::size_t thread_count : kThreadCounts) {
        std::cout << "\nThread count: " << thread_count << "\n";

        printResult(
            "pthread_spinlock::SpinLock",
            averageNanoseconds([&] {
                return benchmarkMutex<pans::SpinLock>(thread_count, target);
            }),
            target);

        printResult(
            "atomic_flag::SpinLock",
            averageNanoseconds([&] {
                return benchmarkMutex<AtomicSpinLock>(thread_count, target);
            }),
            target);

        printResult(
            "std::mutex",
            averageNanoseconds([&] {
                return benchmarkMutex<std::mutex>(thread_count, target);
            }),
            target);
    }

    return EXIT_SUCCESS;
}

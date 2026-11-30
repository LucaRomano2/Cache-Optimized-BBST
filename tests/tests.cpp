#include <iostream>
#include <random>
#include <chrono>
#include <vector>
#include <set>
#include <iomanip>
#include <numeric>
#include <cstdint>
#include <string>

#include "../src/rb_tree.cpp"

std::vector<std::pair<int, int>> generate_operations(int n, int max_value) {
    static std::mt19937 rng(std::random_device{}());

    std::uniform_int_distribution<int> value_dist(0, max_value - 1);
    std::uniform_int_distribution<int> op_dist(0, 2);

    std::vector<std::pair<int, int>> operations;
    operations.reserve(n);

    for (int i = 0; i < n; ++i) {
        operations.emplace_back(op_dist(rng), value_dist(rng));
    }

    return operations;
}

bool correctness_test(int n, int max_value, int iterations) {

    for (int iteration = 0; iteration < iterations; ++iteration) {

        CacheOptimized::RBTree bst;
        std::set<int> reference;

        auto operations = generate_operations(n, max_value);

        for (int i = 0; i < n; ++i) {

            auto [op, value] = operations[i];

            if (op == 0) {
                bst.insert(value);
                reference.insert(value);
            }
            else if (op == 1) {
                bst.remove(value);
                reference.erase(value);
            }
            else {
                bool bst_result = bst.search(value);
                bool set_result = reference.find(value) != reference.end();

                if (bst_result != set_result) {
                    std::cout << "ERROR at iteration " << iteration
                              << ", operation " << i
                              << ", value = " << value << "\n";
                    return false;
                }
            }
        }
    }

    std::cout << "Correctness test PASSED! ("
              << iterations << " iterations)\n";

    return true;
}

void performance_test(int n, int max_value, int iterations) {

    std::vector<double> bst_times;
    std::vector<double> set_times;

    bst_times.reserve(iterations);
    set_times.reserve(iterations);

    std::uint64_t checksum = 0;

    for (int iteration = 0; iteration < iterations; ++iteration) {

        // Generate a different random sequence at every iteration
        auto operations = generate_operations(n, max_value);

        CacheOptimized::RBTree bst;
        std::set<int> reference;

        // RBTree
        auto start = std::chrono::steady_clock::now();

        for (auto [op, value] : operations) {
            if (op == 0)
                bst.insert(value);
            else if (op == 1)
                bst.remove(value);
            else
                checksum += bst.search(value);
        }

        auto end = std::chrono::steady_clock::now();

        bst_times.push_back(
            std::chrono::duration<double, std::milli>(end - start).count()
        );

        // std::set
        start = std::chrono::steady_clock::now();

        for (auto [op, value] : operations) {
            if (op == 0)
                reference.insert(value);
            else if (op == 1)
                reference.erase(value);
            else
                checksum += reference.find(value) != reference.end();
        }

        end = std::chrono::steady_clock::now();

        set_times.push_back(
            std::chrono::duration<double, std::milli>(end - start).count()
        );
    }

    double bst_avg =
        std::accumulate(bst_times.begin(), bst_times.end(), 0.0) / iterations;

    double set_avg =
        std::accumulate(set_times.begin(), set_times.end(), 0.0) / iterations;

    std::cout << std::fixed << std::setprecision(3);

    std::cout << "\n===== PERFORMANCE =====\n";
    std::cout << "Iterations:       " << iterations << "\n";
    std::cout << "Operations:       " << n << "\n\n";

    std::cout << "RBTree average:   " << bst_avg << " ms\n";
    std::cout << "std::set average: " << set_avg << " ms\n";
    std::cout << "Speedup:          " << set_avg / bst_avg << "x\n";
}

int main(int argc, char* argv[]) {

    int N = 1000000;
    int MAX_VALUE = 1000000000;
    int ITERATIONS = 10;

    if (argc > 1) {
        ITERATIONS = std::stoi(argv[1]);
    }

    if (ITERATIONS <= 0) {
        std::cerr << "Iterations must be positive.\n";
        return 1;
    }

    std::cout << "Running correctness tests...\n";

    if (!correctness_test(N, MAX_VALUE, ITERATIONS)) {
        return 1;
    }

    std::cout << "\nRunning performance tests...\n";

    performance_test(N, MAX_VALUE, ITERATIONS);

    return 0;
}
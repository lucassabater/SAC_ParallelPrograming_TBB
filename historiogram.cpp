#include <oneapi/tbb/info.h>
#include <oneapi/tbb/parallel_reduce.h>
#include <oneapi/tbb/parallel_scan.h>
#include <oneapi/tbb/blocked_range.h>
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <chrono>
#include <random> 

using namespace std;
using namespace oneapi;

// Global constants for bin generation
// This ensures 
const int MIN_VAL = 0;      
const int MAX_VAL = 1000;   
const int NUM_BINS = 10;    
const int BIN_SIZE = (MAX_VAL - MIN_VAL) / NUM_BINS; 

// Display function for the accumulated historiogram
void print_histogram(const vector<int> &histogram) {
    int max_label_len = 0;
    vector<string> labels(histogram.size());

    //Create labels simulating the bin ranges
    for (int i = 0; i < (int)histogram.size(); i++) {
        int range_start = MIN_VAL;
        int range_end = MIN_VAL + (i + 1) * BIN_SIZE - 1;

        labels[i] = "[" + to_string(range_start) + " - " + to_string(range_end) + "]";
        max_label_len = max(max_label_len, (int)labels[i].size());
    }

    //Print each value from final historiogram with his label
    cout << "\nFinal Accumulated Results (Uniform Random Data):" << endl;
    for (int i = 0; i < (int)histogram.size(); i++) {
        printf("%-*s : %d\n", max_label_len, labels[i].c_str(), histogram[i]);
    }
}

// Sequential implementation for historiogram problem
vector<int> run_sequential(const vector<int>& data) {
    vector<int> bins(NUM_BINS, 0);

    // Data division in each bin
    for (int val : data) {
        int bin = (val - MIN_VAL) / BIN_SIZE;
        if (bin >= 0 && bin < NUM_BINS) bins[bin]++;
    }

    // Accumulation of each bin data with the previous
    for (int i = 1; i < NUM_BINS; i++) {
        bins[i] += bins[i-1];
    }
    return bins;
}

// Parallel implementation with TBB and lambda functions
vector<int> run_parallel_tbb(const vector<int>& data) {
    
    // Reduce step
    vector<int> freq = tbb::parallel_reduce(
        tbb::blocked_range<size_t>(0, data.size()), 
        vector<int>(NUM_BINS, 0),                   

        // Create each thread local storages and divides the data
        [&data](const tbb::blocked_range<size_t>& r, vector<int> local_bins) -> vector<int> {
            for (size_t i = r.begin(); i < r.end(); i++) {
                int bin = (data[i] - MIN_VAL) / BIN_SIZE;
                if (bin >= 0 && bin < NUM_BINS) {
                    local_bins[bin]++; // Increment local thread storage
                }
            }
            return local_bins; // Pass the local result back to TBB
        },

        // Combines all bins locals into common ones
        [](vector<int> a, const vector<int>& b) -> vector<int> {
            for (int i = 0; i < NUM_BINS; i++) {
                a[i] += b[i]; 
            }
            return a;
        }
    );

    // Scan
    // Given the individual bin values calculated in the reduce step, accumulates the individual bin values to give the final
    // accumulated historiogram
    vector<int> accum(NUM_BINS, 0);
    tbb::parallel_scan(
        tbb::blocked_range<int>(0, NUM_BINS), 
        0,                                    
        [&freq, &accum](const tbb::blocked_range<int>& r, int sum, bool is_final_scan) -> int {
            for (int i = r.begin(); i < r.end(); i++) {
                sum += freq[i]; // Add the current bin's frequency to the running total
                if (is_final_scan) {
                    accum[i] = sum; // Final accumulated value
                }
            }
            return sum; 
        },
        [](int a, int b) { 
            return a + b; 
        }
    );

    return accum;
}


int main() {
    const size_t N = 100000000; 
    vector<int> data(N);

    // Uniform random generation for data
    std::mt19937 generator(42); 
    std::uniform_int_distribution<int> distribution(MIN_VAL, MAX_VAL - 1);

    for (size_t i = 0; i < N; i++) {
        data[i] = distribution(generator);
    }

    // Execute Sequential
    auto s_start = chrono::high_resolution_clock::now();
    vector<int> seq_res = run_sequential(data);
    auto s_end = chrono::high_resolution_clock::now();

    // Execute Parallel
    auto p_start = chrono::high_resolution_clock::now();
    vector<int> par_res = run_parallel_tbb(data);
    auto p_end = chrono::high_resolution_clock::now();

    // Results Output
    print_histogram(par_res);

    // Validation and times
    chrono::duration<double> d_seq = s_end - s_start;
    chrono::duration<double> d_par = p_end - p_start;

    cout << "\nSequential Time: " << d_seq.count() << "s" << endl;
    cout << "Parallel Time:   " << d_par.count() << "s" << endl;
    cout << "Speedup:         " << d_seq.count() / d_par.count() << "x" << endl;
    cout << "Verification for all data:     " << (seq_res == par_res ? "PASS" : "FAIL") << endl;

    return 0;
}
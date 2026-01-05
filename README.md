# Accumulative Histogram using Intel oneTBB

This project implements an **Accumulative Histogram** calculation using two distinct approaches: a standard **Sequential** implementation and a high-performance **Parallel** implementation using the **Intel oneAPI Threading Building Blocks (oneTBB)** library.

---

## 1. Project Overview
The goal is to process a large vector of $100,000,000$ random integers (ranging from $0$ to $999$) and categorize them into $10$ bins. Unlike a standard histogram that shows frequency per bin, an **accumulative histogram** calculates a running total, where each bin $i$ contains the sum of counts for all bins from $0$ to $i$.

### Performance Summary (Actual Execution Results)
* **Sequential Time:** 0.805256s
* **Parallel Time:** 0.108602s
* **Speedup:** **7.41x** (demonstrating effective multi-core utilization)
* **Verification:** **PASS** (Parallel results match Sequential exactly)

---

## 2. Technical Implementation

### Intel TBB & Lambda Patterns
The parallel implementation utilizes **C++17 Lambda Functions** to define work units directly within TBB's generic algorithms. This minimizes boilerplate code and keeps the logic close to the data.

#### Phase 1: `tbb::parallel_reduce` (Counting)

To count frequencies in parallel without thread interference, we use a reduction pattern:
* **Body Lambda:** Each thread receives a `local_bins` vector. It counts frequencies for its specific chunk of data independently using this local buffer to avoid global locks.
* **Join Lambda:** As threads complete their chunks, TBB uses this lambda to merge the local vectors into one final frequency vector by adding corresponding bins.

#### Phase 2: `tbb::parallel_scan` (Accumulation)

Accumulation is naturally serial because each bin depends on the sum of all previous bins. `parallel_scan` solves this using a two-pass approach:
* **Scan Body:** It takes a `sum` (the running total from all previous bins) and adds the current bin's frequency to it. 
* **is_final_scan Flag:** A boolean flag ensuring that the code only saves the results to the final vector once the running total is mathematically guaranteed to be correct.

---

## 3. Sequential vs. Parallel Comparison

| Feature | Sequential Implementation | Parallel Implementation (oneTBB) |
| :--- | :--- | :--- |
| **Execution** | Single-threaded. | Multi-threaded (Recursive splitting). |
| **Data Handling** | Processes elements one by one. | Divides data into "blocked ranges." |
| **Time Complexity** | $O(N)$ for count + $O(B)$ for sum. | $O(N/P)$ for count + $O(B)$ for scan. |
| **Pros** | Simple logic, no overhead. | Massive speedup on large datasets ($N=10^8$). |
| **Cons** | Limited by single-core speed. | Requires TBB library and lambda knowledge. |

---

## 4. Compilation and Execution

### Prerequisites
* **Docker**
* **Intel oneTBB** (included in the `mfisherman/onetbb` image)

### Using the Dockerfile
1. **Build the Image:**
   ```bash
   docker build -t tbb-histogram .
2. **Run the Image:**
   ```bash
   docker run -rm tbb-histogram .

## 5. Result Analysis

Result shows a  **Uniform Random Distribution**. With $N = 100,000,000$ and $10$ bins which generates a lineal acumulation of $\approx 10,000,000$ for each bin.

### Execution Output:

```plaintext
Final Accumulated Results (Uniform Random Data):
[0 - 99]   : 10002209
[0 - 199]  : 20000484
[0 - 299]  : 29998320
[0 - 399]  : 39998515
[0 - 499]  : 50002527
[0 - 599]  : 60006054
[0 - 699]  : 70009334
[0 - 799]  : 80007666
[0 - 899]  : 90003773
[0 - 999]  : 100000000

Sequential Time: 0.805256s
Parallel Time:   0.108602s
Speedup:         7.41475x
Verification for all data:     PASS

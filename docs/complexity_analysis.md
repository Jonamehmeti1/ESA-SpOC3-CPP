# Algorithm Complexity Analysis

**Project:** ESA SpOC-3 — Torso Decompositions  
**Course:** Design and Analysis of Algorithms  
**Implementation:** C++17 (`src/main.cpp`)

## 1. Purpose

This document analyzes the time and space complexity of the algorithms implemented in the project. The algorithms generate vertex-elimination orderings, calculate the width for each threshold, and select non-dominated (Pareto) solutions for two objectives: maximizing torso size and minimizing torso width.

This analysis is based on the **current code** in `src/main.cpp`, rather than a hypothetical implementation. The experimental width values were checked using an independent validator based on the published rules; this is not certification by ESA's official evaluator.

## 2. Notation and data structures

- **n** — number of vertices.
- **m** — number of edges in the original graph.
- **r** — number of calls to `minimumDegreeOrder`; the project's default is 3.
- **dᵢ** — number of active neighbors of the vertex eliminated at step *i*, **after** previously added fill edges.
- **F = Σᵢ dᵢ²** — shorthand for the cost of processing neighbor pairs during a full ordering.

The graph is stored in `vector<unordered_set<int>> adj`, i.e., adjacency sets implemented using hash tables. Lookup, insertion, and removal in an `unordered_set` take **expected average** O(1) time, not guaranteed O(1) in the absolute worst case. During elimination, fill edges can make the graph considerably denser than the original graph.

## 3. Complexity of each component

### 3.1 Graph reading — `readGraph()`

The function reads *m* vertex pairs from the `.gr` file, identifies the maximum vertex ID, and inserts edges while removing duplicates.

- **Expected time:** O(n + m), including initialization of adjacency sets.
- **Space:** O(n + m), because it temporarily stores edge pairs as well as the graph.

This applies to graphs whose vertex IDs span 0 through `n−1`; technically, `n` in the code is `maxId + 1`.

### 3.2 Original ordering — `iota()`

Creates the order `[0, 1, ..., n−1]`.

- **Time:** O(n).
- **Additional space:** O(n) for the permutation.

Generating this ordering is inexpensive; evaluating its width is more costly and is discussed in Section 3.5.

### 3.3 Static-degree ordering — `stable_sort()`

Vertices are sorted once by their **initial** number of neighbors. Their degrees are not updated while building the ordering.

- **Time:** O(n log n) for sorting (`stable_sort` in modern C++ implementations), plus O(n) to copy vertex IDs.
- **Space:** O(n) for the permutation; sorting may also use up to O(n) auxiliary memory.

This method is also evaluated using `suffixWidths()`.

### 3.4 Dynamic minimum-degree ordering — `minimumDegreeOrder()`

At each of the *n* steps, the function:

1. Scans active vertices to find the current minimum degree.
2. Scans them again to build a list of candidates with degree `≤ best + slack`.
3. Selects a candidate (randomly when alternatives are available).
4. Connects all active neighbors of the selected vertex, creating fill edges.
5. Removes the eliminated vertex from the active graph.

**Scanning:** O(n) per step, giving O(n²) overall.  
**Connecting neighbors:** Expected O(dᵢ²) for step *i*, due to two nested loops.  
**Expected time per ordering:**

\[
O\left(n^2 + \sum_{i=1}^{n} d_i^2\right) = O(n^2 + F).
\]

Since `dᵢ ≤ n−i`, a simple upper bound is **O(n³)**. In sparse graphs where degrees remain small during elimination, performance can be much better. However, even an initially sparse graph may become dense because of fill edges.

**Space:** O(n²) in the worst case for the copy of the filled graph, plus O(n) for active-vertex flags, candidate vertices, and the permutation.

**Randomized variants:** The code uses `slack=0` for the first run and `slack=1` for the others. These settings affect vertex selection but **not the asymptotic complexity**.

### 3.5 Evaluating a permutation — `suffixWidths()`

The function copies the graph, checks the permutation, eliminates vertices in order, and records each vertex's degree at elimination time. Finally, it computes suffix maxima in O(n).

- **Expected time:** O(n + m + F), dominated by processing pairs of neighbors; **O(n³)** in the worst structural case.
- **Space:** O(n²) in the worst case for the filled graph copy, plus O(n) for auxiliary arrays.

Every ordering (`original`, `static-degree`, and each `dynamic-min-degree-*`) is evaluated using this function. Therefore, even the original ordering requires substantial computation during **evaluation**, despite being generated in O(n).

### 3.6 Building the Pareto frontier — `paretoFront()`

For each of the *n* thresholds `t`, the function:

1. Selects the smallest width among *k* orderings, where `k=2` for the baseline and `k=2+r` for the improved version.
2. Checks whether the resulting point is dominated by points retained so far.

- **Time:** O(nk + n²) in the worst case, since a linear scan of the frontier can cost up to O(n) for each threshold.
- **Space:** O(n) for the frontier points.

The function traverses thresholds in ascending order; the retained solutions have strictly decreasing widths. `evenlySample()` selects up to 20 points in O(20) time, assuming the fixed limit of 20.

### 3.7 Writing results — `writeJSON()` and `writeReport()`

- `writeJSON()`: writes up to **20** solutions, each containing *n* vertex IDs plus a threshold — **O(20n) = O(n)** time while the limit of 20 is constant.
- `writeReport()`: writes up to O(n) rows for each of the two frontiers — **O(n)** time.
- Additional writing memory is small because output is streamed directly to files.

## 4. Overall program complexity

The program generates two baseline orderings and **r** dynamic orderings. For each of the `k = 2 + r` orderings, it calculates `suffixWidths()`; it also executes `minimumDegreeOrder()` for each of the *r* dynamic orderings.

With variable `r`, a simplified upper bound on expected time is:

\[
O\big((r+1)n^3 + n^2 + rn^2 + n\log n\big)
= O\big((r+1)n^3\big).
\]

This is an **upper bound for the worst structural case**, assuming expected constant-time hash operations. For **r = 3** (the default), it is **O(n³)**. This does not mean every real run takes cubic time.

**Overall space:** **O(n² + (r+2)n)**. The original graph and filled graph copy can require up to O(n²); the program also stores `r+2` permutations and width arrays of size O(n) each. For `r=3`, this simplifies to **O(n²)**.

For the absolute worst case of `unordered_set`, pathological hash collisions could increase the cost of its operations; the bounds above are **expected** bounds for the implementation used.

## 5. Summary table

| Program component | Time | Additional / main space |
|---|---|---|
| `readGraph` | Expected O(n+m) | O(n+m) |
| Original ordering | O(n) | O(n) |
| Static ordering | O(n log n) | O(n) |
| `minimumDegreeOrder` (one run) | Expected O(n² + F), at most O(n³) structurally | O(n²) |
| `suffixWidths` (one run) | Expected O(n+m+F), at most O(n³) structurally | O(n²) |
| `paretoFront` (k orderings) | O(nk + n²) | O(n) |
| JSON output (up to 20 solutions) | O(n) | O(1) additional, excluding existing data |
| **Overall, constant r** | **Expected O(n³) upper bound** | **O(n²)** |

## 6. Relationship to the experiments

The tests used ESA's three graphs:

| Dataset | Vertices (n) | Observation |
|---|---:|---|
| Easy | 1,357 | Large reduction in torso width |
| Medium | 1,399 | More modest improvement |
| Hard | 2,426 | No improvement in the frontier compared with the baseline |

These results measure **solution quality**, not processing speed. Asymptotic complexity cannot be proven from three runs alone. Vertex count is also insufficient to predict runtime: graph density and fill edges have a substantial effect on `F`.

**Limitation of current measurements:** `main.cpp` measures the time spent generating each dynamic ordering and executing `suffixWidths()` in the console, but the `*_comparison.csv` files do not contain those timings. A complete empirical runtime comparison would require saving execution times for each graph and algorithm, in the same repository.

## 7. Conclusion

The original and static orderings are inexpensive to construct, but the quality of their solutions depends on graph structure. The dynamic minimum-degree algorithm performs more work because it repeatedly updates degrees and creates fill edges during elimination. Consequently, its computational complexity is higher, but it achieves smaller torso widths on some graphs.

**The main trade-off:** More computation during the search for a good ordering can produce higher-quality solutions. However, improvements are not guaranteed for every dataset, as demonstrated by the hard graph.

---

**References within the project:** `src/main.cpp`, `results/easy_comparison.csv`, `results/medium_comparison.csv`, `results/hard_comparison.csv`, `docs/performance_analysis.md`, `docs/validation_report.md`.

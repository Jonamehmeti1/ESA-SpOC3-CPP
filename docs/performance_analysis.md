# Performance Analysis — ESA SpOC-3 Torso Decompositions

## 1. Purpose

This experiment compares vertex-elimination ordering strategies for the ESA SpOC-3 Torso Decompositions challenge. The aim is to find useful trade-offs between **torso size (maximize)** and **torso width (minimize)**. We evaluate whether adding a dynamic minimum-degree heuristic improves on a baseline consisting of the original vertex order and a static-degree order.

> **Validation status:** The widths and Pareto fronts reported below were calculated by this project's C++ implementation. They have **not yet been independently verified against the official ESA evaluator**. Consequently, this is a preliminary experimental analysis, not a claim of officially validated scores.

## 2. Experimental setup

Three supplied graph instances were tested with the existing C++ program:

| Dataset | Number of vertices | Source CSV |
|---|---:|---|
| Easy | 1,357 | `results/easy_comparison.csv` |
| Medium | 1,399 | `results/medium_comparison.csv` |
| Hard | 2,426 | `results/hard_comparison.csv` |

The two groups in each CSV are:

- **Baseline:** The Pareto frontier formed from the original input ordering and a static ordering by initial vertex degree.
- **Improved:** The Pareto frontier formed from the baseline orderings **plus** dynamic minimum-degree orderings (including randomized near-minimum-degree variants). The improved group includes baseline options, so it cannot have a worse attainable Pareto frontier under the project's own evaluator.

The algorithm eliminates vertices in a selected permutation. When eliminating a vertex, it connects its remaining neighbors (fill edges). For each cutoff threshold, the program evaluates the surviving torso and stores a non-dominated size–width trade-off.

The CSV format is `group,ordering,threshold,torso_size,torso_width`. The `ordering` field identifies which ordering contributed a point to the corresponding Pareto frontier. These rows are **frontier points**, not independent trial repetitions.

## 3. Full-torso comparison

For a fair direct comparison, use a **full-size torso** in both groups (threshold 0). Lower width means a better result at the same torso size.

| Dataset | Torso size | Baseline width | Improved width | Width reduction | Relative reduction |
|---|---:|---:|---:|---:|---:|
| Easy | 1,357 | 195 | 21 | 174 | 89.23% |
| Medium | 1,399 | 356 | 280 | 76 | 21.35% |
| Hard | 2,426 | 499 | 499 | 0 | 0.00% |

Percentage reduction is computed as:

`(baseline_width - improved_width) / baseline_width * 100`

**Interpretation.** The dynamic minimum-degree strategy provides a large improvement for the easy instance and a smaller improvement for medium. On hard, the improved group does not beat the baseline full-torso width. These values describe **solution quality**, not execution speed.

## 4. Pareto-front comparison

Because the objectives conflict, there is no single universally best solution. A solution **dominates** another if it has at least as large a torso and no greater width, with at least one strict improvement. The Pareto frontier comprises solutions that are not dominated within the evaluated candidates.

| Dataset | Baseline frontier points | Improved frontier points | Points shared by both frontiers | New improved-only size–width pairs |
|---|---:|---:|---:|---:|
| Easy | 196 | 22 | 21 | 1 |
| Medium | 357 | 281 | 280 | 1 |
| Hard | 500 | 500 | 500 | 0 |

The improved-only pairs are:

- **Easy:** (torso size 1,357, width 21), produced by a dynamic minimum-degree ordering.
- **Medium:** (torso size 1,399, width 280), produced by a dynamic minimum-degree variant.
- **Hard:** No new size–width pair; the baseline and improved frontiers match exactly.

The smaller frontier on easy and medium is **not** evidence of poorer performance: the added full-torso point dominates many baseline points. Equally, the number of frontier points is not by itself a score of algorithm quality. The correct comparison considers torso size and width together.

## 5. Discussion

**Easy instance.** The baseline full-torso width is 195; a dynamic minimum-degree ordering reduces it to 21. The resulting strong point removes many previously non-dominated baseline solutions from the combined frontier. This demonstrates that elimination ordering can strongly affect solution quality.

**Medium instance.** The full-torso width improves from 356 to 280. The added heuristic still helps, but less dramatically. Most other frontier pairs remain unchanged.

**Hard instance.** No improvement is observed in the recorded frontier. This does not prove that the hard graph cannot be improved; it shows only that the **tested orderings** did not find better size–width trade-offs under the current evaluation procedure.

## 6. Limitations and next steps

1. **Official validation is pending.** Check the generated `*_improved_submission.json` decision vectors and their objective values using ESA's reference implementation before claiming formal correctness.
2. **Runtime benchmarking is not established by these CSVs.** Although the code uses timing internally, the three comparison CSVs contain no time column. To assess speed, record end-to-end and per-ordering times with consistent hardware, Release/x64 builds, and repeated runs.
3. **The search is limited.** Only a small set of initial/static and dynamic minimum-degree ordering variants was tested. The lack of hard-graph improvement suggests investigating additional ordering heuristics and local-search methods.
4. **Dataset complexity is not simply vertex count.** Structure and connectivity influence fill edges and elimination difficulty, so a larger graph is not automatically harder solely because it has more vertices.
5. **Pareto points are not statistical samples.** Counts of points do not measure statistical confidence or number of experimental runs.

## 7. Conclusion

Across the three tested ESA graph instances, the improved ordering strategy reduced the **calculated** full-torso width by **89.23% on easy**, **21.35% on medium**, and **0% on hard** compared with the baseline. These experiments show the importance of vertex-elimination ordering and the limitations of a single heuristic family. The next essential task is to validate objective calculations with ESA's reference evaluator, then collect consistent timing measurements and explore stronger optimization strategies for the hard instance.

## 8. Reproducibility

Data used for this report (all in the **same repository**):

- `data/easy.gr`, `data/medium.gr`, `data/hard.gr` — graph inputs
- `src/main.cpp` — C++ implementation and CSV/JSON exporter
- `results/easy_comparison.csv`, `results/medium_comparison.csv`, `results/hard_comparison.csv` — experimental Pareto points
- `results/easy_improved_submission.json`, `results/medium_improved_submission.json`, `results/hard_improved_submission.json` — solution decision vectors

The files in `results/` should be retained alongside this report, allowing the comparisons to be reproduced and audited. This document is intended to live at **`docs/performance_analysis.md`** in the existing `ESA-SpOC3-CPP` repository.

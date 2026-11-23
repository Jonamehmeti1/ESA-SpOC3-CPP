# ESA SpOC-3 Torso Decompositions — C++ improved baseline

This complete project opens in **Visual Studio 2022**, using C++17.
It contains the official ESA graph inputs and a greedy minimum-degree optimization baseline.

## Start in Visual Studio

1. Extract the ZIP and open `ESA-SpOC3-CPP.sln`.
2. Choose **Release** and **x64** in the toolbar.
3. Build with **Ctrl+Shift+B**, then run with **Ctrl+F5**.
4. Default test is `data/easy.gr`. Output is written to `results/easy_improved_submission.json`; `results/comparison.csv` contains baseline and improved Pareto points.

No editing of Command Arguments or moving of input files is necessary.

## What's implemented

- Graph loading for official `.gr` files (one zero-based edge per line).
- Correct-by-definition elimination fill, outgoing degrees, and torso suffix widths.
- Original-order and static-degree original baselines.
- Greedy **dynamic** minimum-degree elimination (recomputes active graph after each fill step).
- Three greedy runs by default: one strict minimum degree, two randomized near-minimum-degree runs (`slack=1`).
- Non-dominated tradeoff points (minimize threshold t and width), and selection of up to 20 decision vectors.
- CSV comparisons across the original two-ordering baseline and all included orderings.

## Command line

`ESA-SpOC3-CPP.exe "data\easy.gr" small-graph "results\easy_improved_submission.json" 42 3`

Arguments: input graph, ESA problem ID, output JSON, RNG seed (optional), greedy ordering count 1–20 (optional).

For `medium.gr`, select `medium-graph`; for `hard.gr`, select `large-graph`.
To change test data in Visual Studio use Project Properties → Configuration Properties → Debugging → Command Arguments.

## Notes

The official graph specification is bundled in `docs/ESA-Challenge-README.md`.
The C++ evaluation follows the published eliminate-and-fill rule, but has **not** been checked against ESA's server-side evaluator. Do not confuse a valid JSON file with a scored ESA solution. Benchmark and validate before submission.

The CSV contains the *complete* Pareto fronts of evaluated orders; the JSON contains at most 20 sampled candidates. The heuristic is not globally optimal. Larger graphs may take substantially longer.

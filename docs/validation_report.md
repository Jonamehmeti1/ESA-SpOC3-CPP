# ESA SpOC-3 Challenge 1 — Independent Validation Report

## Scope and source

This report checks the C++ project's results against the *published* ESA Challenge 1 graph-elimination rules. The ESA repository archive `SpOC3-main.zip` contains the official Challenge 1 README and the three `.gr` input graphs, but no Challenge 1 Python evaluator source file. Consequently, the checks below **are not official ESA evaluator scores**.

## Published definition used

For each decision vector `[permutation, t]`, the permutation must contain each graph vertex exactly once, and `0 <= t < n`. Vertices are eliminated left-to-right, and each eliminated vertex's remaining neighbors are made adjacent (fill edges). The torso contains the last `n-t` vertices, and torso width is the maximum filled-graph outdegree of the vertices in this suffix. Challenge 1 permits at most 20 decision vectors per submission.

Source: `SpOC3-main/Challenge 1 Torso Decompositions/README.md` in ESA's published repository archive.

## Results checked

| Dataset | Input graph | Decision-vector data available for independent check | Result |
|---|---|---|---|
| Easy | `easy.gr` | 20 vectors from the project's `easy_improved_submission.json` in the previously uploaded project archive | **Passed**: 20 valid permutations, 20 out of 20 widths match `easy_comparison.csv` |
| Medium | `medium.gr` | CSV available; updated `medium_improved_submission.json` not provided in this inspection | **Pending**: cannot verify solution permutations and widths independently |
| Hard | `hard.gr` | CSV available; updated `hard_improved_submission.json` not provided in this inspection | **Pending**: cannot verify solution permutations and widths independently |

Easy's complete-torso candidate has size **1,357** and independently calculated width **21**. The easy JSON contains **3 unique permutations** among the 20 submitted solutions. The width check uses a separate Python implementation based on the published elimination procedure, rather than calling the C++ evaluator.

## Remaining steps

1. Place `scripts/validate_esa_results.py` inside the **existing** `ESA-SpOC3-CPP` project folder.
2. Ensure `data/{easy,medium,hard}.gr`, `results/{easy,medium,hard}_improved_submission.json`, and `results/{easy,medium,hard}_comparison.csv` are present in that same project folder.
3. Open a terminal from the repository root and execute `py -3 scripts/validate_esa_results.py` on Windows (or `python3 scripts/validate_esa_results.py` where available). It requires only the standard Python library.
4. Save the terminal output as `docs/validation_output.txt` if desired.
5. If ESA's Python evaluator becomes available, compare its `fitness` output separately with these independent calculations, and update the report.

**Caution:** A valid JSON file and matching calculated widths do not establish Pareto optimality or an official leaderboard score. No execution-time benchmarks were verified in this report.

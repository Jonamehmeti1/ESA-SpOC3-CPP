"""Independent ESA SpOC-3 Challenge 1 check, using only Python standard library.
Run from repository root: py -3 scripts/validate_esa_results.py
This implements the PUBLISHED graph-elimination definition, not ESA's private/official evaluator.
"""
import csv
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SPECS = [('easy', 'small-graph'), ('medium', 'medium-graph'), ('hard', 'large-graph')]


def graph_from_edges(path):
    if not path.is_file():
        raise FileNotFoundError(path)
    edges = []
    maximum = -1
    with path.open(encoding='utf-8') as f:
        for lineno, line in enumerate(f, 1):
            if not line.strip():
                continue
            parts = line.split()
            if len(parts) != 2:
                raise ValueError(f'{path}:{lineno}: expected two vertex IDs')
            u, v = map(int, parts)
            if u < 0 or v < 0 or u == v:
                raise ValueError(f'{path}:{lineno}: invalid edge')
            maximum = max(maximum, u, v)
            edges.append((u, v))
    if maximum < 0:
        raise ValueError('Empty graph')
    adj = [set() for _ in range(maximum + 1)]
    for u, v in edges:
        adj[u].add(v)
        adj[v].add(u)
    return adj


def suffix_widths(graph, order):
    # Separate Python implementation of the published elimination procedure.
    adj = [neighbors.copy() for neighbors in graph]
    n = len(adj)
    outdegrees = []
    for v in order:
        neighbors = list(adj[v])
        outdegrees.append(len(neighbors))
        for i, u in enumerate(neighbors):
            adj[u].update(neighbors[:i])
            adj[u].update(neighbors[i + 1:])
            adj[u].discard(v)
            adj[u].discard(u)
        adj[v].clear()
    widths = [0] * n
    high = 0
    for i in range(n - 1, -1, -1):
        high = max(high, outdegrees[i])
        widths[i] = high
    return widths


def validate(name, problem):
    graph_path = ROOT / 'data' / (name + '.gr')
    json_path = ROOT / 'results' / (name + '_improved_submission.json')
    csv_path = ROOT / 'results' / (name + '_comparison.csv')
    if not json_path.is_file() or not graph_path.is_file():
        print(f'{name}: SKIPPED (missing {graph_path if not graph_path.is_file() else json_path})')
        return False
    graph = graph_from_edges(graph_path)
    n = len(graph)
    data = json.loads(json_path.read_text(encoding='utf-8'))
    if not isinstance(data, list) or len(data) != 1:
        raise ValueError(f'{name}: JSON must contain one problem object')
    entry = data[0]
    if entry.get('challenge') != 'spoc-3-torso-decompositions' or entry.get('problem') != problem:
        raise ValueError(f'{name}: incorrect challenge or problem ID')
    vectors = entry.get('decisionVector')
    if not isinstance(vectors, list) or not 1 <= len(vectors) <= 20:
        raise ValueError(f'{name}: must have 1 to 20 candidate vectors')
    comparison = {}
    if csv_path.is_file():
        with csv_path.open(newline='', encoding='utf-8') as f:
            for row in csv.DictReader(f):
                if row['group'] == 'improved':
                    comparison[int(row['threshold'])] = int(row['torso_width'])
    cache = {}
    discrepancies = []
    for i, vec in enumerate(vectors, 1):
        if not isinstance(vec, list) or len(vec) != n + 1 or not all(type(v) is int for v in vec):
            raise ValueError(f'{name}: candidate {i}: invalid length or non-integer entries')
        order, t = vec[:-1], vec[-1]
        if sorted(order) != list(range(n)) or not (0 <= t < n):
            raise ValueError(f'{name}: candidate {i}: invalid permutation or threshold')
        key = tuple(order)
        if key not in cache:
            cache[key] = suffix_widths(graph, order)
        width = cache[key][t]
        if t in comparison and comparison[t] != width:
            discrepancies.append((i, n-t, t, width, comparison[t]))
        print(f'{name:6s} | candidate {i:2} | torso size {n-t:4} | independent width {width:3}'
              + (f' | CSV {comparison[t]:3}' if t in comparison else ''))
    print(f'{name}: {len(vectors)} valid candidate vectors, {len(cache)} unique permutations; '
          f'CSV disagreements={len(discrepancies)}')
    for i, size, t, got, expected in discrepancies:
        print(f'  MISMATCH candidate={i} size={size} threshold={t}: independent={got}, CSV={expected}')
    return not discrepancies


def main():
    passed = True
    for name, problem in SPECS:
        try:
            passed = validate(name, problem) and passed
        except Exception as exc:
            passed = False
            print(f'{name}: ERROR: {exc}', file=sys.stderr)
    print('\nIndependent published-rule check:', 'PASSED' if passed else 'INCOMPLETE / FAILED')
    return 0 if passed else 1


if __name__ == '__main__':
    sys.exit(main())

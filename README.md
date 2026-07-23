C++ implementations from the Algorithms and Data Structures course lab (Unipr), graded 30 cum laude
Task 1 implements LSD Radix Sort in two passes (base 128), with instrumented counting of memory reads per pass.

Task 2 works on binary trees: flipping, computing depth and height, checking balance and completeness, and finding the lowest common ancestor of two nodes. It also exports the tree structure to a Graphviz .dot file for visualization.

Task 3 runs DFS on a graph, detects cycles, and performs a backtracking search for a path matching a given sequence of node values.

Task 4 covers two shortest-path algorithms: Task_4_1.cpp implements Dijkstra's algorithm using an indexed min-heap, while Task_4_2.cpp implements Bellman-Ford with negative-cycle detection.

Task 5 builds a Minimum Spanning Tree using Kruskal's algorithm (quicksort for edge ordering, union-find for cycle detection), applied to a real dataset of distances between Italian cities.

Task 6 is a token-based diff tool for source files: a custom tokenizer splits code into typed tokens, then a Needleman-Wunsch–style alignment identifies matched, renamed, added, and deleted tokens between two files.

Each file compiles independently:
g++ -O2 Task_1.cpp -o task1
./task1

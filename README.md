# Maximum agreement subtree

Compares rooted trees that share the same set of labelled leaves. For every
pair of trees the program prints the minimum number of leaves that have to be
removed from both so that the remaining trees are isomorphic. This is the
[maximum agreement subtree](https://en.wikipedia.org/wiki/Maximum_agreement_subtree_problem)
problem: the answer is the number of leaves minus the size of the largest
subtree both trees agree on.

## How it works

Internal nodes of each tree are numbered in pre-order. A table `best[i][j]`
holds the result for the subtree of node `i` in the first tree and node `j`
in the second, filled from the deepest nodes upwards. Each cell is the larger
of two options:

1. one subtree fits entirely inside a single child of the other node;
2. the children of both nodes are paired one-to-one, and the results of the
   pairs are added up.

Option 2 is a maximum-weight matching. It is solved by trying every
permutation of the longer child list, which is simple and fast enough for
small trees (about ten leaves), but grows factorially with the number of
children of a single node.

## Build

Requires CMake 3.16+ and a C++17 compiler.

```sh
cmake -S . -B build
cmake --build build
```

## Test

```sh
ctest --test-dir build --output-on-failure
```

Each test pipes `tests/<name>.in` into the program and compares the output
with `tests/<name>.expected`.

## Input format

```
T                 number of trees
tree 1            T trees in Newick format, one per line, each ending with ';'
...
tree T
```

Leaves are labelled with the integers `1..L`, and every tree must contain each
label exactly once. Lines must not contain spaces.

## Output

One line per pair of trees, in the order (1,2), (1,3), ..., (2,3), ...

## Example

```
3
(1,2,(3,4));
((4,3),2,1);
((1,3),(2,4));
```

Output:

```
0
2
2
```

The first two trees differ only in the order of children, so nothing has to be
removed. The third tree agrees with them on at most two leaves.

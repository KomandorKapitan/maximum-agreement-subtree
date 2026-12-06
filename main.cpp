// Maximum agreement subtree for rooted, leaf-labelled trees.
//
// Reads trees in Newick format (for example "(1,(2,3),4);") that share the
// same leaf labels 1..L. For every pair of trees prints the minimum number of
// leaves that have to be removed from both so that they become isomorphic.

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <deque>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using Matrix = std::vector<std::vector<int>>;

struct Node {
    // Leaf label (positive), or the negated 1-based index of an internal node.
    int value = 0;
    Node* parent = nullptr;
    Node* firstChild = nullptr;
    Node* nextSibling = nullptr;
};

struct Tree {
    std::deque<Node> nodes;        // owns the nodes; a deque keeps pointers stable
    std::vector<Node*> internal;   // internal nodes in pre-order, root first
    int leafCount = 0;
    // containsLeaf[i][label] is 1 when the subtree of internal node i (1-based)
    // contains the leaf with that label.
    Matrix containsLeaf;
};

static Node* addNode(Tree& tree, int value, Node* current, bool asFirstChild) {
    tree.nodes.emplace_back();
    Node* node = &tree.nodes.back();
    node->value = value;
    if (asFirstChild) {
        node->parent = current;
        current->firstChild = node;
    } else {
        node->parent = current->parent;
        current->nextSibling = node;
    }
    return node;
}

// Parses a single tree. Returns false when the text is not a valid tree.
static bool parseTree(const std::string& text, Tree& tree) {
    if (text.empty() || text[0] != '(') {
        return false;
    }
    tree.nodes.emplace_back();
    Node* current = &tree.nodes.back();
    current->value = -1;
    tree.internal.push_back(current);

    bool asFirstChild = true;  // the next node opens a child list
    bool expectNode = true;    // the next token must be a leaf or '('
    std::size_t i = 1;
    while (i < text.size() && text[i] != ';') {
        char token = text[i];
        if (token == '(' && expectNode) {
            int index = static_cast<int>(tree.internal.size()) + 1;
            current = addNode(tree, -index, current, asFirstChild);
            tree.internal.push_back(current);
            asFirstChild = true;
            i++;
        } else if (std::isdigit(static_cast<unsigned char>(token)) && expectNode) {
            int label = 0;
            while (i < text.size() && std::isdigit(static_cast<unsigned char>(text[i]))) {
                label = label * 10 + (text[i] - '0');
                i++;
            }
            if (label < 1) {
                return false;
            }
            current = addNode(tree, label, current, asFirstChild);
            tree.leafCount++;
            expectNode = false;
        } else if (token == ',' && !expectNode && current->parent != nullptr) {
            asFirstChild = false;
            expectNode = true;
            i++;
        } else if (token == ')' && !expectNode && current->parent != nullptr) {
            current = current->parent;
            i++;
        } else {
            return false;
        }
    }
    return i < text.size() && current == tree.internal[0] && !expectNode;
}

// Fills containsLeaf. Returns false unless the leaves are exactly 1..leafCount.
static bool buildLeafSets(Tree& tree) {
    int internalCount = static_cast<int>(tree.internal.size());
    tree.containsLeaf.assign(internalCount + 1, std::vector<int>(tree.leafCount + 1, 0));

    // Children always come later in pre-order, so going backwards visits them first.
    for (int i = internalCount; i >= 1; i--) {
        for (Node* child = tree.internal[i - 1]->firstChild; child != nullptr; child = child->nextSibling) {
            if (child->value > 0) {
                if (child->value > tree.leafCount || tree.containsLeaf[i][child->value] == 1) {
                    return false;
                }
                tree.containsLeaf[i][child->value] = 1;
            } else {
                for (int label = 1; label <= tree.leafCount; label++) {
                    if (tree.containsLeaf[-child->value][label] == 1) {
                        if (tree.containsLeaf[i][label] == 1) {
                            return false;
                        }
                        tree.containsLeaf[i][label] = 1;
                    }
                }
            }
        }
    }
    return true;
}

static std::vector<int> childValues(const Node* node) {
    std::vector<int> values;
    for (const Node* child = node->firstChild; child != nullptr; child = child->nextSibling) {
        values.push_back(child->value);
    }
    return values;
}

// Tries every assignment by permuting the longer side of the weight matrix.
// Only the first `pairs` entries of `order` take part in the sum.
static int bestAssignment(std::vector<int>& order, int from, int pairs, const Matrix& weights,
                          bool permuteColumns, int best) {
    int last = static_cast<int>(order.size()) - 1;
    if (from == last || from == pairs) {
        int sum = 0;
        for (int k = 0; k < pairs; k++) {
            sum += permuteColumns ? weights[k + 1][order[k]] : weights[order[k]][k + 1];
        }
        return std::max(best, sum);
    }
    for (int k = from; k <= last; k++) {
        std::swap(order[from], order[k]);
        best = bestAssignment(order, from + 1, pairs, weights, permuteColumns, best);
        std::swap(order[from], order[k]);
    }
    return best;
}

// Maximum total weight of a one-to-one pairing of rows with columns.
// Rows and columns of `weights` are 1-based.
static int maxWeightMatching(const Matrix& weights, int rows, int columns) {
    bool permuteColumns = columns >= rows;
    int longer = std::max(rows, columns);
    std::vector<int> order(longer);
    for (int k = 0; k < longer; k++) {
        order[k] = k + 1;
    }
    return bestAssignment(order, 0, std::min(rows, columns), weights, permuteColumns, 0);
}

// Number of leaves in the largest subtree shared by both trees.
static int maximumAgreementSubtree(const Tree& a, const Tree& b) {
    int aCount = static_cast<int>(a.internal.size());
    int bCount = static_cast<int>(b.internal.size());

    // best[i][j]: result for the subtrees of a's internal node i and b's internal node j.
    Matrix best(aCount + 1, std::vector<int>(bCount + 1, 0));

    for (int j = bCount; j >= 1; j--) {
        std::vector<int> bChildren = childValues(b.internal[j - 1]);
        int columns = static_cast<int>(bChildren.size());

        for (int i = aCount; i >= 1; i--) {
            std::vector<int> aChildren = childValues(a.internal[i - 1]);
            int rows = static_cast<int>(aChildren.size());

            // Option 1: the whole of one subtree fits inside a single child of the other.
            int result = 0;
            for (int bChild : bChildren) {
                if (bChild < 0) {
                    result = std::max(result, best[i][-bChild]);
                }
            }
            for (int aChild : aChildren) {
                if (aChild < 0) {
                    result = std::max(result, best[-aChild][j]);
                }
            }

            // Option 2: pair the children of both nodes with each other.
            Matrix weights(rows + 1, std::vector<int>(columns + 1, 0));
            for (int row = 1; row <= rows; row++) {
                for (int column = 1; column <= columns; column++) {
                    int aChild = aChildren[row - 1];
                    int bChild = bChildren[column - 1];
                    if (aChild > 0 && bChild > 0) {
                        weights[row][column] = aChild == bChild ? 1 : 0;
                    } else if (aChild > 0) {
                        weights[row][column] = b.containsLeaf[-bChild][aChild];
                    } else if (bChild > 0) {
                        weights[row][column] = a.containsLeaf[-aChild][bChild];
                    } else {
                        weights[row][column] = best[-aChild][-bChild];
                    }
                }
            }
            best[i][j] = std::max(result, maxWeightMatching(weights, rows, columns));
        }
    }
    return best[1][1];
}

int main() {
    int treeCount;
    if (!(std::cin >> treeCount) || treeCount < 0) {
        std::cerr << "Invalid input: expected the number of trees\n";
        return 1;
    }

    std::vector<Tree> forest(treeCount);
    for (int i = 0; i < treeCount; i++) {
        std::string text;
        if (!(std::cin >> text) || !parseTree(text, forest[i]) || !buildLeafSets(forest[i])) {
            std::cerr << "Invalid input: tree " << i + 1 << " is not a valid tree with leaves 1..L\n";
            return 1;
        }
        if (forest[i].leafCount != forest[0].leafCount) {
            std::cerr << "Invalid input: tree " << i + 1 << " has a different number of leaves\n";
            return 1;
        }
    }

    for (int i = 0; i < treeCount - 1; i++) {
        for (int j = i + 1; j < treeCount; j++) {
            std::cout << forest[0].leafCount - maximumAgreementSubtree(forest[i], forest[j]) << '\n';
        }
    }
    return 0;
}

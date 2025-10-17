#include <vector>
#include <algorithm>
#include <numeric>
#include "gtest/gtest.h"

/*
    Motivation: LeetCode 3656. Determine if a Simple Graph Exists

    You are given an integer array degrees, where degrees[i] represents the desired degree of the ith vertex.
    Your task is to determine if there exists an undirected simple graph with exactly these vertex degrees.
    A simple graph has no self-loops or parallel edges between the same pair of vertices.
    Return true if such a graph exists, otherwise return false.

    ------------------------------------------------------------------------
    The Erdős–Gallai Theorem (1959)
    ------------------------------------------------------------------------
    The Erdős–Gallai theorem provides a necessary and sufficient condition
    for a sequence of nonnegative integers to be the degree sequence of a
    simple *undirected* graph.

    Formally, let degrees = [d1, d2, ..., dn] be a sequence of nonnegative
    integers sorted in non-increasing order (d1 >= d2 >= ... >= dn).
    Then this sequence is graphical (i.e., corresponds to some simple
    undirected graph) if and only if:

        1. The sum of all degrees is even, and
        2. For every k from 1 to n, the following inequality holds:

            sum(d1 .. dk) <= k * (k - 1) + sum_{i = k+1 to n}(min(di, k))

    Intuitively:
    - The left-hand side counts how many “edge-ends” are required by
      the top k vertices.
    - The right-hand side gives an upper bound on how many connections
      these vertices can have among themselves (k*(k−1)) plus how many
      connections they can make with the remaining vertices
      (each of which can connect to at most k of them).

    If both conditions hold, there exists at least one simple undirected
    graph whose vertex degrees match the given sequence.

    ------------------------------------------------------------------------
    Directed Graphs (for comparison)
    ------------------------------------------------------------------------
    The Erdős–Gallai theorem applies *only to undirected simple graphs*.
    Directed graphs (digraphs) have two degree sequences:
        - in-degree[i]: number of incoming edges to vertex i
        - out-degree[i]: number of outgoing edges from vertex i

    In such cases, the appropriate condition is given by the
    Fulkerson–Chen–Anstee theorem, which provides criteria for whether
    a given pair of in-degree and out-degree sequences correspond to a
    valid directed graph.

    Key differences:

    | Property           | Undirected Graph                     | Directed Graph                         |
    |--------------------|--------------------------------------|----------------------------------------|
    | Degree type        | One (total degree)                   | Two (in-degree, out-degree)            |
    | Theorem            | Erdős–Gallai theorem                 | Fulkerson–Chen–Anstee theorem          |
    | Edge contribution  | Each edge adds 2 to total degree sum | Each edge adds 1 to in- and out-degree |
    | Sum constraint     | Sum of degrees must be even          | Sum(in-degrees) = Sum(out-degrees)     |
    | Graph type handled | Simple (no loops/multi-edges)        | Simple digraphs (no parallel arcs)     |

    ------------------------------------------------------------------------
    In summary:
    - Use Erdős–Gallai for undirected simple graphs.
    - Use Fulkerson–Chen–Anstee for directed graphs.

*/


struct SimpleGraphChecker
{
public:
    bool simpleGraphExists(std::vector<int>& degrees)
    {
        if (degrees.empty()) return true;
        long long totalDegrees{std::accumulate(degrees.begin(), degrees.end(), 0ll)};
        if (totalDegrees % 2 != 0) return false;

        int n = degrees.size();
        std::sort(degrees.begin(), degrees.end(), std::greater<int>{});
        std::vector<long long> prefix(n);
        prefix[0] = degrees[0];
        for (int i{1}; i < n; ++i) prefix[i] = prefix[i - 1] + degrees[i];

        for (int k{1}; k <= n; ++k) {
            long long left{prefix[k - 1]};
            int index = std::lower_bound(degrees.begin() + k, degrees.end(), k, std::greater<int>()) - degrees.begin();

            long long right{};
            if (index > k) right += 1LL * (index - k) * k; // all degrees[k..index-1] >= k
            if (index < n) right += prefix[n - 1] - (index == 0 ? 0 : prefix[index - 1]); // rest are < k
            
            if (left > 1ll * k * (k - 1) + right) return false;
        }

        return true;;
    }
};

TEST(SimpleGraphChecker, EmptyGraph)
{
    std::vector<int> degrees{};
    SimpleGraphChecker checker;
    EXPECT_TRUE(checker.simpleGraphExists(degrees));
}

TEST(SimpleGraphChecker, SingleVertex)
{
    std::vector<int> degrees{0};
    SimpleGraphChecker checker;
    EXPECT_TRUE(checker.simpleGraphExists(degrees));
}

TEST(SimpleGraphChecker, TwoConnectedVertices)
{
    std::vector<int> degrees{1, 1};
    SimpleGraphChecker checker;
    EXPECT_TRUE(checker.simpleGraphExists(degrees));
}

TEST(SimpleGraphChecker, ImpossibleOddSum)
{
    std::vector<int> degrees{3, 3, 3};
    SimpleGraphChecker checker;
    EXPECT_FALSE(checker.simpleGraphExists(degrees)); // sum = 9, odd
}

TEST(SimpleGraphChecker, SimpleTriangle)
{
    std::vector<int> degrees{2, 2, 2};
    SimpleGraphChecker checker;
    EXPECT_TRUE(checker.simpleGraphExists(degrees)); // K3 complete triangle
}

TEST(SimpleGraphChecker, StarGraph)
{
    std::vector<int> degrees{3, 1, 1, 1};
    SimpleGraphChecker checker;
    EXPECT_TRUE(checker.simpleGraphExists(degrees)); // center + 3 leaves
}

TEST(SimpleGraphChecker, PathOfFour)
{
    std::vector<int> degrees{2, 2, 1, 1};
    SimpleGraphChecker checker;
    EXPECT_TRUE(checker.simpleGraphExists(degrees)); // simple path of length 3
}

TEST(SimpleGraphChecker, InvalidHighDegree)
{
    std::vector<int> degrees{4, 3, 3, 3};
    SimpleGraphChecker checker;
    EXPECT_FALSE(checker.simpleGraphExists(degrees)); // vertex with degree 4 in n=4 graph impossible
}

TEST(SimpleGraphChecker, CompleteGraph4)
{
    std::vector<int> degrees{3, 3, 3, 3};
    SimpleGraphChecker checker;
    EXPECT_TRUE(checker.simpleGraphExists(degrees)); // complete graph K4
}

TEST(SimpleGraphChecker, NonGraphicalSequence)
{
    std::vector<int> degrees{3, 3, 1, 1, 1};
    SimpleGraphChecker checker;
    EXPECT_FALSE(checker.simpleGraphExists(degrees));
}

int main(int argc, char** argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
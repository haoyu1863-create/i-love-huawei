#define main e17_program_main
#include "e17_tree_solution.cpp"
#undef main

static int failures = 0;

static void check(bool ok, const char *message) {
    if (!ok) {
        ++failures;
        cerr << "FAIL: " << message << '\n';
    }
}

static E17TreeInfo analyze(int n, const vector<int> &dur, const vector<pair<int, int>> &edges) {
    vector<vector<int>> pred(n), succ(n);
    for (auto [u, v] : edges) {
        pred[v].push_back(u);
        succ[u].push_back(v);
    }
    return e17AnalyzeTree(dur,
        [&](int v) -> const vector<int> & { return pred[v]; },
        [&](int v) -> const vector<int> & { return succ[v]; });
}

int main() {
    {
        auto t = analyze(4, {1, 2, 3, 4}, {{0, 1}, {1, 2}, {2, 3}});
        check(t.isTree && t.root == 0, "chain detection");
        check(t.subtreeWork[t.root] == 10 && t.height[t.root] == 10, "chain work/height");
        check(t.maxBranchWidth == 1 && t.maxFrontierWidth == 1 && t.leaves == 1, "chain width");
    }
    {
        auto t = analyze(5, {1, 1, 1, 1, 1}, {{0, 1}, {0, 2}, {0, 3}, {0, 4}});
        check(t.isTree && t.subtreeWork[t.root] == 5 && t.height[t.root] == 2, "star detection/work");
        check(t.maxBranchWidth == 4 && t.maxFrontierWidth == 4 && t.leaves == 4, "star width");
    }
    {
        vector<pair<int, int>> edges = {{0, 1}, {0, 2}, {1, 3}, {1, 4}, {2, 5}, {2, 6}};
        auto t = analyze(7, {1, 1, 1, 1, 1, 1, 1}, edges);
        check(t.isTree && t.height[t.root] == 3, "binary detection/height");
        check(t.maxBranchWidth == 2 && t.maxFrontierWidth == 4 && t.leaves == 4, "binary width");
    }
    {
        auto t = analyze(3, {1, 2, 3}, {{2, 0}, {2, 1}});
        check(t.isTree && t.root == 2 && t.subtreeWork[2] == 6, "nonzero root");
    }
    check(!analyze(3, {1, 1, 1}, {{0, 1}, {0, 2}, {1, 2}}).isTree, "extra DAG edge rejected");
    check(!analyze(3, {1, 1, 1}, {{0, 1}, {0, 1}}).isTree, "duplicate edge rejected");
    check(!analyze(2, {1, 1}, {{0, 0}}).isTree, "self-loop rejected");
    check(!analyze(5, {1, 1, 1, 1, 1}, {{0, 1}, {1, 4}, {2, 3}, {3, 2}}).isTree,
          "disconnected cycle rejected");
    {
        auto t = analyze(1, {7}, {});
        check(t.isTree && t.root == 0 && t.subtreeWork[0] == 7 && t.height[0] == 7,
              "single-node tree");
    }
    if (failures == 0) cout << "e17 tree metrics: all checks passed\n";
    return failures ? 1 : 0;
}

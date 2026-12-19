#include <bits/stdc++.h>
using namespace std;

#ifndef E14_A1
#define E14_A1 1
#endif
#ifndef E14_A2
#define E14_A2 1
#endif

#define READY_MODE 2
#define ADMIT_MODE 1

#ifndef E15_SORT_MODE
#define E15_SORT_MODE 3
#endif

// E28: 0=current dispatch, 1=forced rolling, 2=forced adaptive,
// 3=first-batch legal-prefix selector. Forced modes are diagnostic only.
#ifndef E28_FORCE_MODE
#define E28_FORCE_MODE 3
#endif


struct TokenInput {
    vector<string> prefix;
    size_t pos = 0;
    bool fail = false;

    bool read(string &s) {
        if (pos < prefix.size()) {
            s = prefix[pos++];
            return true;
        }
        return bool(std::cin >> s);
    }

    template <class T>
    TokenInput &operator>>(T &value) {
        string s;
        if (!read(s)) {
            fail = true;
            return *this;
        }
        if constexpr (is_integral_v<T>) {
            char *end = nullptr;
            errno = 0;
            long long parsed = strtoll(s.c_str(), &end, 10);
            if (end == s.c_str() || errno != 0) fail = true;
            else value = static_cast<T>(parsed);
        } else {
            std::istringstream ss(s);
            if (!(ss >> value)) fail = true;
        }
        return *this;
    }

    explicit operator bool() const { return !fail; }
};
static TokenInput in;

// E15_SORT_MODE: 0=criticalPath, 1=estimatedRemaining, 2=criticalPath/sumDur,
// 3=sumDur/criticalPath, 4=criticalPath/totalTensor, 5=totalTensor/criticalPath,
// 6=arrival/criticalPath (oldest first), 7=criticalPath/arrival.
template <class Task>
static bool e15AdmissionLess(const Task &x, const Task &y) {
#if E15_SORT_MODE == 0
    if (x.criticalPath != y.criticalPath) return x.criticalPath < y.criticalPath;
#elif E15_SORT_MODE == 1
    if (x.estimatedRemaining != y.estimatedRemaining) return x.estimatedRemaining < y.estimatedRemaining;
    if (x.criticalPath != y.criticalPath) return x.criticalPath < y.criticalPath;
#elif E15_SORT_MODE == 2
    if (x.criticalPath != y.criticalPath) return x.criticalPath < y.criticalPath;
    if (x.sumDur != y.sumDur) return x.sumDur < y.sumDur;
    if (x.totalTensor != y.totalTensor) return x.totalTensor < y.totalTensor;
    if (x.arrival != y.arrival) return x.arrival < y.arrival;
#elif E15_SORT_MODE == 3
    if (x.sumDur != y.sumDur) return x.sumDur < y.sumDur;
    if (x.criticalPath != y.criticalPath) return x.criticalPath < y.criticalPath;
    if (x.totalTensor != y.totalTensor) return x.totalTensor < y.totalTensor;
    if (x.arrival != y.arrival) return x.arrival < y.arrival;
#elif E15_SORT_MODE == 4
    if (x.criticalPath != y.criticalPath) return x.criticalPath < y.criticalPath;
    if (x.totalTensor != y.totalTensor) return x.totalTensor < y.totalTensor;
    if (x.sumDur != y.sumDur) return x.sumDur < y.sumDur;
    if (x.arrival != y.arrival) return x.arrival < y.arrival;
#elif E15_SORT_MODE == 5
    if (x.totalTensor != y.totalTensor) return x.totalTensor < y.totalTensor;
    if (x.criticalPath != y.criticalPath) return x.criticalPath < y.criticalPath;
    if (x.sumDur != y.sumDur) return x.sumDur < y.sumDur;
    if (x.arrival != y.arrival) return x.arrival < y.arrival;
#elif E15_SORT_MODE == 6
    if (x.arrival != y.arrival) return x.arrival < y.arrival;
    if (x.criticalPath != y.criticalPath) return x.criticalPath < y.criticalPath;
    if (x.sumDur != y.sumDur) return x.sumDur < y.sumDur;
    if (x.totalTensor != y.totalTensor) return x.totalTensor < y.totalTensor;
#elif E15_SORT_MODE == 7
    if (x.criticalPath != y.criticalPath) return x.criticalPath < y.criticalPath;
    if (x.arrival != y.arrival) return x.arrival < y.arrival;
    if (x.sumDur != y.sumDur) return x.sumDur < y.sumDur;
    if (x.totalTensor != y.totalTensor) return x.totalTensor < y.totalTensor;
#endif
    return x.id < y.id;
}

struct E17TreeInfo {
    bool isTree = false;
    int root = -1;
    vector<int> parent, order, depth, height, branchWidth;
    vector<long long> subtreeWork;
    int maxBranchWidth = 0;
    int maxFrontierWidth = 0;
    int leaves = 0;
};

template <class Pred, class Succ>
static E17TreeInfo e17AnalyzeTree(const vector<int> &dur, Pred pred, Succ succ) {
    E17TreeInfo info;
    int n = (int)dur.size();
    int edgeCount = 0, roots = 0;
    for (int v = 0; v < n; ++v) {
        edgeCount += (int)pred(v).size();
        if (pred(v).empty()) ++roots;
        if (pred(v).size() > 1) return info;
    }
    if (n == 0 || edgeCount != n - 1 || roots != 1) return info;

    info.parent.assign(n, -1);
    info.order.reserve(n);
    for (int v = 0; v < n; ++v) {
        if (pred(v).empty()) {
            info.root = v;
        } else {
            int p = pred(v)[0];
            if (p < 0 || p >= n || p == v) return info;
            info.parent[v] = p;
        }
    }
    info.order.push_back(info.root);
    for (size_t at = 0; at < info.order.size(); ++at) {
        int v = info.order[at];
        for (int w : succ(v)) {
            if (info.parent[w] != v) return info;
            info.order.push_back(w);
        }
    }
    if ((int)info.order.size() != n) return info;

    info.depth.assign(n, 0);
    vector<int> frontier(n, 0);
    for (int v : info.order) {
        ++frontier[info.depth[v]];
        info.maxFrontierWidth = max(info.maxFrontierWidth, frontier[info.depth[v]]);
        for (int w : succ(v)) info.depth[w] = info.depth[v] + 1;
    }
    info.subtreeWork.assign(n, 0);
    info.height.assign(n, 0);
    info.branchWidth.assign(n, 0);
    for (auto it = info.order.rbegin(); it != info.order.rend(); ++it) {
        int v = *it;
        info.subtreeWork[v] = dur[v];
        info.height[v] = dur[v];
        info.branchWidth[v] = (int)succ(v).size();
        if (succ(v).empty()) ++info.leaves;
        for (int w : succ(v)) {
            info.subtreeWork[v] += info.subtreeWork[w];
            info.height[v] = max(info.height[v], dur[v] + info.height[w]);
            info.branchWidth[v] = max(info.branchWidth[v], info.branchWidth[w]);
        }
        info.maxBranchWidth = max(info.maxBranchWidth, info.branchWidth[v]);
    }
    info.isTree = true;
    return info;
}

namespace adaptive {

using ll = long long;

struct Edge {
    int u, v, size;
};

struct Task {
    int id, n, m;
    int arrival = 0;
    vector<int> dur;
    vector<Edge> edges;
    vector<vector<int>> pred, succ;
    vector<int> crit;
    vector<char> state; // 0 waiting, 1 ready, 2 running, 3 done
    ll totalTensor = 0;
    ll sumDur = 0;
    ll criticalPath = 0;
    ll estimatedRemaining = 0;
    ll minFeasibleMemory = 0;
};

struct ReadyItem {
    ll crit;
    int dur;
    int tid;
    int v;
    bool operator<(const ReadyItem &other) const {
#if READY_MODE == 0
        if (crit != other.crit) return crit < other.crit;
        if (dur != other.dur) return dur < other.dur;
#elif READY_MODE == 1
        if (dur != other.dur) return dur < other.dur;
        if (crit != other.crit) return crit < other.crit;
#elif READY_MODE == 2
        if (tid != other.tid) return tid > other.tid;
        if (v != other.v) return v > other.v;
#elif READY_MODE == 3
        if (crit != other.crit) return crit > other.crit;
        if (dur != other.dur) return dur < other.dur;
#endif
        if (tid != other.tid) return tid > other.tid;
        return v > other.v;
    }
};

struct GPU {
    ll cap = 0;
    ll reserved = 0;
    ll actualMem = 0;
    ll remainingWork = 0;
    int running = 0;
    priority_queue<ReadyItem> ready;
};

static int K, B;
static vector<ll> capacities;
static vector<GPU> gpus;
static unordered_map<int, Task> tasks;
static vector<int> waiting;
static bool waitingDirty = true;
static ll waitingMinMemory = LLONG_MAX;
static priority_queue<tuple<int, int, int, int>, vector<tuple<int, int, int, int>>, greater<tuple<int, int, int, int>>> runningEvents;

static void prepareTask(Task &task) {
    task.pred.assign(task.n, {});
    task.succ.assign(task.n, {});
    task.state.assign(task.n, 0);
    task.totalTensor = 0;
    task.sumDur = 0;
    for (int &d : task.dur) task.sumDur += d;
    for (const Edge &e : task.edges) {
        task.pred[e.v].push_back(e.u);
        task.succ[e.u].push_back(e.v);
        task.totalTensor += e.size;
    }
    task.minFeasibleMemory = task.totalTensor;
    task.crit.assign(task.n, 0);
    task.criticalPath = 0;
    for (int v = task.n - 1; v >= 0; --v) {
        int best = 0;
        for (int w : task.succ[v]) best = max(best, task.crit[w]);
        task.crit[v] = task.dur[v] + best;
        task.criticalPath = max(task.criticalPath, (ll)task.crit[v]);
    }
    task.estimatedRemaining = max(task.criticalPath, (task.sumDur + B - 1) / B);
}

static int chooseGPU(const Task &task, int mode) {
    int best = -1;
    ll bestScore = LLONG_MAX;
    for (int g = 0; g < K; ++g) {
        if (gpus[g].cap - gpus[g].reserved < task.minFeasibleMemory) continue;
        ll score;
        if (mode == 0) {
            // Baseline-like best fit: larger GPU index first.
            score = -g;
        } else {
            ll work = gpus[g].remainingWork + task.sumDur;
            ll steps = (work + B - 1) / B;
            score = steps * 1000000LL + gpus[g].reserved * 1000LL / max(1LL, gpus[g].cap) - g;
        }
        if (best == -1 || score < bestScore) {
            best = g;
            bestScore = score;
        }
    }
    return best;
}

static void admitTasks(int /*t*/, int mode) {
    if (waiting.empty()) {
        waitingDirty = false;
        waitingMinMemory = LLONG_MAX;
        return;
    }
    ll maxFree = 0;
    for (int g = 0; g < K; ++g) maxFree = max(maxFree, gpus[g].cap - gpus[g].reserved);
    if (maxFree < waitingMinMemory) return;

    // Priority fields are immutable after input, so only arrivals dirty the order.
    if (waitingDirty) {
        sort(waiting.begin(), waiting.end(), [&](int a, int b) {
            return e15AdmissionLess(tasks[a], tasks[b]);
        });
        waitingDirty = false;
    }
    vector<int> still;
    ll nextMinMemory = LLONG_MAX;
    for (int id : waiting) {
        Task &task = tasks[id];
        int g = chooseGPU(task, mode);
        if (g < 0) {
            still.push_back(id);
            nextMinMemory = min(nextMinMemory, task.minFeasibleMemory);
            continue;
        }
        gpus[g].reserved += task.totalTensor;
        gpus[g].remainingWork += task.sumDur;
        for (int v = 0; v < task.n; ++v) {
            if (task.pred[v].empty()) {
                task.state[v] = 1;
                gpus[g].ready.push({task.crit[v], task.dur[v], task.id, v});
            }
        }
    }
    waiting.swap(still);
    waitingMinMemory = nextMinMemory;
}

struct ReleaseItem {
    int gpu;
    int tid;
    int v;
    ll inputSum;
};

static vector<ReleaseItem> processCompletions(int t) {
    vector<ReleaseItem> releases;
    int finishTime = t + 1;
    while (!runningEvents.empty() && get<0>(runningEvents.top()) == finishTime) {
        auto [f, g, tid, v] = runningEvents.top();
        runningEvents.pop();
        Task &task = tasks[tid];
        task.state[v] = 3;
        --gpus[g].running;
        ll inSum = 0;
        for (const Edge &e : task.edges) if (e.v == v) inSum += e.size;
        releases.push_back({g, tid, v, inSum});
        for (int w : task.succ[v]) {
            if (task.state[w] != 0) continue;
            bool allDone = true;
            for (int p : task.pred[w]) if (task.state[p] != 3) { allDone = false; break; }
            if (allDone) {
                task.state[w] = 1;
                gpus[g].ready.push({task.crit[w], task.dur[w], task.id, w});
            }
        }
    }
    return releases;
}

static void applyReleases(const vector<ReleaseItem> &releases) {
    for (const auto &r : releases) {
        gpus[r.gpu].reserved -= r.inputSum;
        gpus[r.gpu].actualMem -= r.inputSum;
    }
}

static vector<array<int, 4>> launchReady(int t) {
    vector<array<int, 4>> out;
    for (int g = 0; g < K; ++g) {
        vector<ReadyItem> deferred;
        while (!gpus[g].ready.empty() && gpus[g].running < B) {
            ReadyItem item = gpus[g].ready.top();
            gpus[g].ready.pop();
            Task &task = tasks[item.tid];
            int v = item.v;
            if (task.state[v] != 1) continue;
            ll outSum = 0;
            for (const Edge &e : task.edges) if (e.u == v) outSum += e.size;
            if (gpus[g].actualMem + outSum > gpus[g].cap) {
                deferred.push_back(item);
                continue;
            }
            task.state[v] = 2;
            ++gpus[g].running;
            gpus[g].remainingWork -= task.dur[v];
            gpus[g].actualMem += outSum;
            out.push_back({task.id, v + 1, t + 1, g + 1});
            runningEvents.push({t + 1 + task.dur[v], g, task.id, v});
        }
        for (const auto &item : deferred) gpus[g].ready.push(item);
    }
    return out;
}

static vector<array<int, 4>> fastForward(int startT, int mode, ll totalKernels, ll &scheduled) {
    vector<array<int, 4>> all;
    int sim = startT;
    ll iterations = 0;
    while (scheduled < totalKernels) {
        if (++iterations > totalKernels * 4 + 1000) break;
        auto releases = processCompletions(sim);
        applyReleases(releases);
        admitTasks(sim, mode);
        auto decisions = launchReady(sim);
        for (auto &d : decisions) all.push_back(d);
        scheduled += decisions.size();
        if (scheduled >= totalKernels) break;

        ll next = LLONG_MAX;
        if (!runningEvents.empty()) next = (ll)get<0>(runningEvents.top()) - 1;
        if (next <= sim) next = sim + 1;
        if (next == LLONG_MAX) next = sim + 1;
        sim = (int)next;
    }
    return all;
}

int adaptive_main(int N, int K_, int B_) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    K = K_;
    B = B_;
    capacities.resize(K);
    gpus.resize(K);
    for (int g = 0; g < K; ++g) {
        in >> capacities[g];
        gpus[g].cap = capacities[g];
    }
    int arrived = 0;
    ll totalKernels = 0, scheduled = 0;
    int admissionMode = ADMIT_MODE;
    while (true) {
        int t = 0, incoming = 0;
        if (!(in >> t >> incoming)) break;
        for (int j = 0; j < incoming; ++j) {
            Task task;
            in >> task.id >> task.n >> task.m;
            task.arrival = t;
            task.dur.resize(task.n);
            for (int &x : task.dur) in >> x;
            task.edges.resize(task.m);
            for (Edge &e : task.edges) {
                in >> e.u >> e.v >> e.size;
                --e.u; --e.v;
            }
            prepareTask(task);
            int taskId = task.id;
            tasks[taskId] = std::move(task);
            waiting.push_back(taskId);
            waitingDirty = true;
            waitingMinMemory = min(waitingMinMemory, tasks[taskId].minFeasibleMemory);
            ++arrived;
            totalKernels += tasks[taskId].n;
        }
        if (arrived == N) {
            auto decisions = fastForward(t, admissionMode, totalKernels, scheduled);
            cout << decisions.size() << '\n';
            for (auto &d : decisions) cout << d[0] << ' ' << d[1] << ' ' << d[2] << ' ' << d[3] << '\n';
            cout.flush();
            break;
        }

        auto releases = processCompletions(t);
        applyReleases(releases);
        admitTasks(t, admissionMode);
        auto decisions = launchReady(t);
        cout << decisions.size() << '\n';
        for (auto &d : decisions) cout << d[0] << ' ' << d[1] << ' ' << d[2] << ' ' << d[3] << '\n';
        cout.flush();
        scheduled += decisions.size();
        if (arrived == N && scheduled == totalKernels) break;
    }
    return 0;
}
}

namespace e21 {

using ll = long long;

#ifndef E21_AGING_WEIGHT
#define E21_AGING_WEIGHT 1
#endif
#ifndef E21_READY_AGE_WEIGHT
#define E21_READY_AGE_WEIGHT 0
#endif
#ifndef E21_FIRST_BONUS
#define E21_FIRST_BONUS 2048
#endif
#ifndef E21_RELEASE_WEIGHT
#define E21_RELEASE_WEIGHT 4
#endif

struct Edge { int u, v, size; };

struct Task {
    int id, n, m;
    int arrival = 0;
    int firstStart = -1;
    bool launched = false;
    vector<int> dur;
    vector<Edge> edges;
    vector<vector<int>> pred, succ;
    vector<int> crit;
    vector<ll> inSum, outSum;
    vector<unsigned char> state; // 0 waiting, 1 ready, 2 running, 3 done
    ll totalTensor = 0;
    ll sumDur = 0;
    ll criticalPath = 0;
    ll estimatedRemaining = 0;
    ll remainingWork = 0;
    ll remainingTensor = 0;
};

struct ReadyItem {
    int tid, v;
    ll readySince;
};

static int K, B;
static int running = 0;
static ll capacity = 0, reserved = 0, actualMem = 0;
static unordered_map<int, Task> tasks;
static vector<int> waiting;
static vector<ReadyItem> ready;
static bool waitingDirty = true;
static ll waitingMinMemory = LLONG_MAX;
static priority_queue<tuple<ll, int, int>, vector<tuple<ll, int, int>>, greater<tuple<ll, int, int>>> runningEvents;

static void prepareTask(Task &task) {
    task.pred.assign(task.n, {});
    task.succ.assign(task.n, {});
    task.inSum.assign(task.n, 0);
    task.outSum.assign(task.n, 0);
    task.state.assign(task.n, 0);
    task.totalTensor = 0;
    task.sumDur = 0;
    for (int d : task.dur) task.sumDur += d;
    for (const Edge &e : task.edges) {
        task.pred[e.v].push_back(e.u);
        task.succ[e.u].push_back(e.v);
        task.inSum[e.v] += e.size;
        task.outSum[e.u] += e.size;
        task.totalTensor += e.size;
    }
    task.crit.assign(task.n, 0);
    task.criticalPath = 0;
    for (int v = task.n - 1; v >= 0; --v) {
        int best = 0;
        for (int w : task.succ[v]) best = max(best, task.crit[w]);
        task.crit[v] = task.dur[v] + best;
        task.criticalPath = max(task.criticalPath, (ll)task.crit[v]);
    }
    task.estimatedRemaining = max(task.criticalPath, (task.sumDur + B - 1) / B);
    task.remainingWork = task.sumDur;
    task.remainingTensor = task.totalTensor;
}

static void admitTasks(int now) {
    if (waiting.empty()) {
        waitingDirty = false;
        waitingMinMemory = LLONG_MAX;
        return;
    }
    const ll maxFree = capacity - reserved;
    if (maxFree < waitingMinMemory) return;

    // E13: arrivals alone dirty the immutable admission order.
    if (waitingDirty) {
        sort(waiting.begin(), waiting.end(), [&](int a, int b) {
            return e15AdmissionLess(tasks[a], tasks[b]);
        });
        waitingDirty = false;
    }
    vector<int> still;
    ll nextMinMemory = LLONG_MAX;
    for (int id : waiting) {
        Task &task = tasks[id];
        if (reserved + task.totalTensor > capacity) {
            still.push_back(id);
            nextMinMemory = min(nextMinMemory, task.totalTensor);
            continue;
        }
        reserved += task.totalTensor;
        for (int v = 0; v < task.n; ++v) {
            if (task.pred[v].empty()) {
                task.state[v] = 1;
                ready.push_back({task.id, v, now});
            }
        }
    }
    waiting.swap(still);
    waitingMinMemory = nextMinMemory;
}

static void processCompletions(int now) {
    const ll finishLimit = (ll)now + 1;
    while (!runningEvents.empty() && get<0>(runningEvents.top()) <= finishLimit) {
        auto [finish, tid, v] = runningEvents.top();
        runningEvents.pop();
        Task &task = tasks[tid];
        const ll completedAt = finish - 1;
        task.state[v] = 3;
        --running;
        const ll released = task.inSum[v];
        reserved -= released;
        actualMem -= released;
        task.remainingTensor -= released;
        for (int w : task.succ[v]) {
            if (task.state[w] != 0) continue;
            bool allDone = true;
            for (int p : task.pred[w]) {
                if (task.state[p] != 3) { allDone = false; break; }
            }
            if (allDone) {
                task.state[w] = 1;
                ready.push_back({task.id, w, completedAt});
            }
        }
    }
}

static ll readyScore(const Task &task, int v, const ReadyItem &item, ll now, ll available) {
    const ll work = max(1LL, task.remainingWork);
    const ll srpt = max<ll>(task.crit[v], (work + available - 1) / available);
    const ll age = max(0LL, now - task.arrival);
    const ll readyAge = max(0LL, now - item.readySince);
    ll score = srpt * 1024LL;
    score -= age * E21_AGING_WEIGHT;
    score -= readyAge * E21_READY_AGE_WEIGHT;
    if (!task.launched) score -= E21_FIRST_BONUS;

    // When memory is tight, prefer work that returns tensor storage quickly.
    const ll pressure = reserved * 1024LL / max(1LL, capacity);
    const ll releaseRate = task.remainingTensor / work;
    score -= E21_RELEASE_WEIGHT * pressure / (1LL + releaseRate);
    return score;
}

static bool releaseFaster(const Task &a, const Task &b) {
    const ll wa = max(1LL, a.remainingWork), wb = max(1LL, b.remainingWork);
    const ll lhs = a.remainingTensor * wb, rhs = b.remainingTensor * wa;
    if (lhs != rhs) return lhs > rhs;
    if (a.arrival != b.arrival) return a.arrival < b.arrival;
    if (a.id != b.id) return a.id < b.id;
    return false;
}

static int chooseReady(int now) {
    int best = -1;
    ll bestScore = LLONG_MAX;
    const ll available = max(1, B - running);
    for (int i = 0; i < (int)ready.size(); ++i) {
        const ReadyItem &item = ready[i];
        Task &task = tasks[item.tid];
        if (task.state[item.v] != 1) continue;
        if (actualMem + task.outSum[item.v] > capacity) continue;
        const ll score = readyScore(task, item.v, item, now, available);
        bool better = best < 0 || score < bestScore;
        if (!better && score == bestScore) {
            const Task &bestTask = tasks[ready[best].tid];
            better = releaseFaster(task, bestTask);
            if (!releaseFaster(task, bestTask) && !releaseFaster(bestTask, task)) {
                if (task.arrival != bestTask.arrival) better = task.arrival < bestTask.arrival;
                else if (task.id != bestTask.id) better = task.id < bestTask.id;
                else better = item.v < ready[best].v;
            }
        }
        if (better) {
            best = i;
            bestScore = score;
        }
    }
    return best;
}

static vector<array<int, 4>> launchReady(int now) {
    vector<array<int, 4>> out;
    size_t kept = 0;
    for (const ReadyItem &item : ready) {
        if (tasks[item.tid].state[item.v] == 1) ready[kept++] = item;
    }
    ready.resize(kept);
    while (running < B) {
        const int chosen = chooseReady(now);
        if (chosen < 0) break;
        ReadyItem item = ready[chosen];
        ready[chosen] = ready.back();
        ready.pop_back();
        Task &task = tasks[item.tid];
        const int v = item.v;
        const int start = now + 1;
        task.state[v] = 2;
        if (!task.launched) {
            task.launched = true;
            task.firstStart = start;
        }
        ++running;
        task.remainingWork -= task.dur[v];
        actualMem += task.outSum[v];
        runningEvents.push({(ll)start + task.dur[v], task.id, v});
        out.push_back({task.id, v + 1, start, 1});
    }
    return out;
}

static vector<array<int, 4>> fastForward(int startT, ll totalKernels, ll &scheduled) {
    vector<array<int, 4>> all;
    int sim = startT;
    ll iterations = 0;
    while (scheduled < totalKernels) {
        if (++iterations > totalKernels * 4 + 1000) break;
        processCompletions(sim);
        admitTasks(sim);
        auto decisions = launchReady(sim);
        for (auto &d : decisions) all.push_back(d);
        scheduled += (ll)decisions.size();
        if (scheduled >= totalKernels) break;
        if (runningEvents.empty()) break;
        ll next = (ll)get<0>(runningEvents.top()) - 1;
        if (next <= sim) next = sim + 1;
        sim = (int)next;
    }
    return all;
}

static void printDecisions(const vector<array<int, 4>> &decisions) {
    cout << decisions.size() << '\n';
    for (const auto &d : decisions) cout << d[0] << ' ' << d[1] << ' ' << d[2] << ' ' << d[3] << '\n';
    cout.flush();
}

int e21_main(int N, int K_, int B_) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    K = K_;
    B = B_;
    capacity = 0;
    in >> capacity;
    int arrived = 0;
    ll totalKernels = 0, scheduled = 0;
    while (true) {
        int now = 0, incoming = 0;
        if (!(in >> now >> incoming)) break;
        for (int j = 0; j < incoming; ++j) {
            Task task;
            in >> task.id >> task.n >> task.m;
            task.arrival = now;
            task.dur.resize(task.n);
            for (int &x : task.dur) in >> x;
            task.edges.resize(task.m);
            for (Edge &e : task.edges) {
                in >> e.u >> e.v >> e.size;
                --e.u; --e.v;
            }
            prepareTask(task);
            const int taskId = task.id;
            tasks[taskId] = std::move(task);
            waiting.push_back(taskId);
            waitingDirty = true;
            waitingMinMemory = min(waitingMinMemory, tasks[taskId].totalTensor);
            ++arrived;
            totalKernels += tasks[taskId].n;
        }
        if (arrived == N) {
            auto decisions = fastForward(now, totalKernels, scheduled);
            printDecisions(decisions);
            break;
        }
        processCompletions(now);
        admitTasks(now);
        auto decisions = launchReady(now);
        printDecisions(decisions);
        scheduled += (ll)decisions.size();
    }
    return 0;
}

}

namespace rolling {

using ll = long long;
static constexpr ll INF = (1LL << 60);

struct Edge { int u, v, size; };

struct Task {
    int id, n, m;
    int arrival = 0;
    vector<int> dur;
    vector<Edge> edges;
    vector<vector<int>> pred, succ;
    vector<int> crit;
    ll totalTensor = 0;
    ll sumDur = 0;
    ll criticalPath = 0;
    ll estimatedRemaining = 0;
    E17TreeInfo tree;
};

struct Event {
    ll pos = 0, neg = 0;
    int conc = 0;
    bool empty() const { return pos == 0 && neg == 0 && conc == 0; }
};

struct GPU {
    ll cap = 0;
    map<ll, Event> events;
    unordered_map<ll, pair<ll, int>> stateCache;
    vector<ll> eventTimes;
    vector<pair<ll, int>> prefixState;
    ll totalDelta = 0;
    int totalConc = 0;

    void clear() {
        events.clear();
        stateCache.clear();
        eventTimes.clear();
        prefixState.clear();
        totalDelta = 0;
        totalConc = 0;
    }

    void rebuildIndex() {
        eventTimes.clear();
        prefixState.clear();
        eventTimes.reserve(events.size());
        prefixState.reserve(events.size() + 1);
        ll mem = 0;
        int conc = 0;
        for (const auto &[at, ev] : events) {
            eventTimes.push_back(at);
            prefixState.push_back({mem, conc});
            mem += ev.pos - ev.neg;
            conc += ev.conc;
        }
        prefixState.push_back({mem, conc});
        totalDelta = mem;
        totalConc = conc;
    }

    pair<ll, int> stateBefore(ll tm) {
        if (events.empty() || tm > eventTimes.back()) return {totalDelta, totalConc};
        auto cached = stateCache.find(tm);
        if (cached != stateCache.end()) return cached->second;
        auto it = lower_bound(eventTimes.begin(), eventTimes.end(), tm);
        pair<ll, int> state = prefixState[(size_t)(it - eventTimes.begin())];
        stateCache.emplace(tm, state);
        return state;
    }
};

struct Plan {
    vector<int> start;
    ll duration = 0, peak = 0, peakConc = 0;
    int concurrency = 0;
    vector<pair<ll, Event>> events;
};

struct Candidate {
    bool ok = false;
    ll cost = INF, completion = INF, first = INF, begin = INF;
    ll loadPressure = 0, memoryPressure = 0;
    int gpu = -1, variant = -1;
    Plan plan;
};

struct Commit {
    int id, n;
    Candidate cand;
};

static int K, B;
static vector<ll> capacities;
static vector<GPU> gpus;
static ll globalMakespan = 0, globalMaxFirst = 0;
static bool e17SmallCaseTreeVariants = false;
static chrono::steady_clock::time_point e17RollingDeadline;

static bool e17RollingExpired() {
    return chrono::steady_clock::now() >= e17RollingDeadline;
}

static void computeCriticalPath(Task &task) {
    task.crit.assign(task.n, 0);
    task.totalTensor = 0;
    task.sumDur = 0;
    task.criticalPath = 0;
    for (int d : task.dur) task.sumDur += d;
    for (const Edge &e : task.edges) task.totalTensor += e.size;
    if (e17SmallCaseTreeVariants) {
        task.tree = e17AnalyzeTree(task.dur,
            [&](int v) -> const vector<int> & { return task.pred[v]; },
            [&](int v) -> const vector<int> & { return task.succ[v]; });
    }
    for (int v = task.n - 1; v >= 0; --v) {
        int best = 0;
        for (int w : task.succ[v]) best = max(best, task.crit[w]);
        task.crit[v] = task.dur[v] + best;
        task.criticalPath = max(task.criticalPath, (ll)task.crit[v]);
    }
    task.estimatedRemaining = max(task.criticalPath, (task.sumDur + B - 1) / B);
}

static Plan makePlan(const Task &task, int variant, int concurrency = -1) {
    Plan plan;
    int limit = concurrency > 0 ? concurrency : B;
    plan.concurrency = limit;
    plan.start.assign(task.n, -1);
    vector<int> indeg(task.n);
    for (int v = 0; v < task.n; ++v) indeg[v] = (int)task.pred[v].size();
    vector<ll> key(task.n);
    for (int v = 0; v < task.n; ++v) {
        switch (variant) {
            case 0: key[v] = (ll)task.crit[v] * 1000000LL + task.dur[v]; break;
            case 1: key[v] = (ll)task.dur[v] * 1000000LL + task.crit[v]; break;
            case 2: key[v] = -(ll)task.crit[v] * 1000000LL - task.dur[v]; break;
            case 3: key[v] = -v; break;
            case 4: key[v] = (ll)task.crit[v] * 2000000LL + task.dur[v]; break;
            case 5: key[v] = (ll)task.crit[v] * 1000000LL + (ll)task.dur[v] * 2; break;
            case 6: key[v] = (ll)task.succ[v].size() * 1000000000LL + (ll)task.crit[v] * 1000000LL + task.dur[v]; break;
            case 8:
                if (task.tree.isTree) {
                    key[v] = (ll)task.tree.subtreeWork[v] * 1000000000LL
                             + (ll)task.tree.height[v] * 1000000LL
                             + (ll)task.tree.branchWidth[v] * 1000LL + task.dur[v];
                } else {
                    key[v] = -(ll)task.succ[v].size() * 1000000000LL - (ll)task.crit[v] * 1000000LL - task.dur[v];
                }
                break;
            case 9:
                if (task.tree.isTree) {
                    key[v] = (ll)task.tree.height[v] * 1000000000000LL
                             + (ll)task.tree.subtreeWork[v] * 1000000LL
                             + (ll)task.tree.branchWidth[v] * 1000LL + task.dur[v];
                } else {
                    key[v] = -(ll)task.succ[v].size() * 1000000000LL - (ll)task.crit[v] * 1000000LL - task.dur[v];
                }
                break;
            default: key[v] = -(ll)task.succ[v].size() * 1000000000LL - (ll)task.crit[v] * 1000000LL - task.dur[v]; break;
        }
    }
    using ReadyItem = pair<ll, int>;
    priority_queue<ReadyItem, vector<ReadyItem>, greater<ReadyItem>> ready;
    for (int v = 0; v < task.n; ++v) if (indeg[v] == 0) ready.push({-key[v], v});
    using RunItem = pair<int, int>;
    priority_queue<RunItem, vector<RunItem>, greater<RunItem>> running;
    int time = 0, done = 0, runningCount = 0;
    while (done < task.n) {
        while (!running.empty() && running.top().first == time) {
            int v = running.top().second; running.pop();
            --runningCount; ++done;
            for (int w : task.succ[v]) if (--indeg[w] == 0) ready.push({-key[w], w});
        }
        while (!ready.empty() && runningCount < limit) {
            int v = ready.top().second; ready.pop();
            plan.start[v] = time;
            running.push({time + task.dur[v], v});
            ++runningCount;
        }
        if (done == task.n) break;
        if (running.empty()) break;
        time = running.top().first;
    }
    int minStart = INT_MAX, maxFinish = INT_MIN;
    for (int v = 0; v < task.n; ++v) {
        minStart = min(minStart, plan.start[v]);
        maxFinish = max(maxFinish, plan.start[v] + task.dur[v]);
    }
    plan.duration = (ll)maxFinish - minStart;
    vector<pair<ll, Event>> rawEvents;
    rawEvents.reserve(2 * (task.edges.size() + task.n));
    for (const Edge &e : task.edges) {
        rawEvents.push_back({plan.start[e.u], {e.size, 0, 0}});
        rawEvents.push_back({plan.start[e.v] + task.dur[e.v] - 1, {0, e.size, 0}});
    }
    for (int v = 0; v < task.n; ++v) {
        rawEvents.push_back({plan.start[v], {0, 0, 1}});
        rawEvents.push_back({plan.start[v] + task.dur[v], {0, 0, -1}});
    }
    sort(rawEvents.begin(), rawEvents.end(), [](const auto &a, const auto &b) {
        return a.first < b.first;
    });
    for (const auto &[tm, ev] : rawEvents) {
        if (plan.events.empty() || plan.events.back().first != tm) {
            plan.events.push_back({tm, ev});
        } else {
            Event &dst = plan.events.back().second;
            dst.pos += ev.pos;
            dst.neg += ev.neg;
            dst.conc += ev.conc;
        }
    }
    ll mem = 0; int conc = 0;
    for (const auto &[tm, ev] : plan.events) {
        mem += ev.pos; conc += ev.conc;
        plan.peak = max(plan.peak, mem);
        plan.peakConc = max(plan.peakConc, (ll)conc);
        mem -= ev.neg;
        plan.peak = max(plan.peak, mem);
    }
    plan.events.erase(remove_if(plan.events.begin(), plan.events.end(), [](const auto &item) {
        return item.second.empty();
    }), plan.events.end());
    return plan;
}

#if E14_A1
// Between two consecutive alignments the merged event order, and therefore
// feasibility, is unchanged.  Both the alignment and the following integer
// start matter: at the alignment allocations precede releases, while one tick
// later the release is already reflected in stateBefore(begin).
static ll nextCriticalBegin(const GPU &gpu, const Plan &plan, ll begin) {
    ll next = INF;
    for (const auto &[gpuTime, ev] : gpu.events) {
        if (gpuTime < begin) continue;
        ll maxOffset = gpuTime - begin - 1;
        auto it = upper_bound(plan.events.begin(), plan.events.end(), maxOffset,
                              [](ll value, const pair<ll, Event> &item) {
                                  return value < item.first;
                              });
        if (it != plan.events.begin()) {
            --it;
            next = min(next, gpuTime - it->first);
        }
        maxOffset = gpuTime - begin;
        it = upper_bound(plan.events.begin(), plan.events.end(), maxOffset,
                         [](ll value, const pair<ll, Event> &item) {
                             return value < item.first;
                         });
        if (it != plan.events.begin()) {
            --it;
            next = min(next, gpuTime - it->first + 1);
        }
    }
    return next;
}
#endif

static bool profileFits(GPU &gpu, const Plan &plan, ll begin, ll &jump) {
    ll end = begin + plan.duration;
    auto [mem, conc] = gpu.stateBefore(begin);
    auto gi = gpu.events.lower_bound(begin);
    size_t pi = 0;
    bool bad = false;
    while ((gi != gpu.events.end() && gi->first <= end) ||
           (pi < plan.events.size() && plan.events[pi].first <= plan.duration)) {
        ll tm = INF;
        if (gi != gpu.events.end() && gi->first <= end) tm = min(tm, gi->first);
        if (pi < plan.events.size() && plan.events[pi].first <= plan.duration) {
            tm = min(tm, begin + plan.events[pi].first);
        }
        if (tm == INF) break;
        ll pos = 0, neg = 0; int dc = 0;
        if (gi != gpu.events.end() && gi->first == tm) {
            pos += gi->second.pos; neg += gi->second.neg; dc += gi->second.conc; ++gi;
        }
        if (pi < plan.events.size() && begin + plan.events[pi].first == tm) {
            const Event &ev = plan.events[pi++].second;
            pos += ev.pos; neg += ev.neg; dc += ev.conc;
        }
        mem += pos; conc += dc;
        if (mem < 0 || conc < 0 || mem > gpu.cap || conc > B) bad = true;
        mem -= neg;
        if (mem < 0 || conc < 0 || mem > gpu.cap || conc > B) bad = true;
        if (bad && mem >= 0 && conc >= 0 && mem <= gpu.cap && conc <= B) {
#if E14_A1
            jump = nextCriticalBegin(gpu, plan, begin);
#else
            jump = (tm == begin ? begin + 1 : tm);
#endif
            return false;
        }
    }
    if (bad) {
#if E14_A1
        jump = nextCriticalBegin(gpu, plan, begin);
#else
        jump = end + 1;
#endif
        return false;
    }
    jump = begin + 1; return true;
}

static ll earliestProfileFit(GPU &gpu, const Plan &plan, ll minBegin) {
    if (plan.peak > gpu.cap || plan.peakConc > B) return INF;
    if (gpu.events.empty() || minBegin > gpu.events.rbegin()->first) return minBegin;
    ll t = minBegin;
    while (t < INF) {
        ll jump = t + 1;
        if (profileFits(gpu, plan, t, jump)) return t;
        if (jump <= t) jump = t + 1;
        t = jump;
    }
    return INF;
}

static pair<ll, ll> placementPressure(GPU &gpu, const Plan &plan, ll begin) {
    auto [mem, conc] = gpu.stateBefore(begin);
    auto at = gpu.events.find(begin);
    if (at != gpu.events.end()) {
        mem += at->second.pos;
        conc += at->second.conc;
    }
    ll load = (conc + plan.peakConc) * 1000 / max(1, B);
    ll memory = (mem + plan.peak) * 1000 / max(1LL, gpu.cap);
    return {load, memory};
}

static bool betterCandidate(const Candidate &next, const Candidate &best) {
    if (!best.ok) return true;
    if (next.cost != best.cost) return next.cost < best.cost;
#if E14_A2
    if (next.loadPressure != best.loadPressure) return next.loadPressure < best.loadPressure;
    if (next.memoryPressure != best.memoryPressure) return next.memoryPressure < best.memoryPressure;
#endif
    if (next.completion != best.completion) return next.completion < best.completion;
    if (next.begin != best.begin) return next.begin < best.begin;
    if (capacities[next.gpu] != capacities[best.gpu]) return capacities[next.gpu] < capacities[best.gpu];
    return next.variant < best.variant;
}

static Candidate evaluateTask(const Task &task, int currentT, bool allowTreeVariants) {
    Candidate best;
    static constexpr int smallVariants[] = {0, 1, 2, 3, 4, 5, 6, 7};
    static constexpr int denseVariants[] = {0, 3, 6};
    static constexpr int smallTreeVariants[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    static constexpr int denseTreeVariants[] = {0, 3, 6, 8, 9};
    bool dense = task.n >= 200 || task.m >= 600;
    const int *variants = dense ? denseVariants : smallVariants;
    int variantCount = dense ? 3 : 8;
    bool usefulTree = task.tree.isTree && task.tree.maxBranchWidth >= 2 &&
        (int)task.succ[task.tree.root].size() < task.n - 1;
    if (allowTreeVariants && usefulTree) {
        variants = dense ? denseTreeVariants : smallTreeVariants;
        variantCount = dense ? 5 : 10;
    }
    vector<int> limits;
#if E14_A2
    limits.push_back(1);
    while (limits.back() * 2 < B) limits.push_back(limits.back() * 2);
    if (limits.back() != B) limits.push_back(B);
#else
    limits.push_back(B);
#endif
    for (int vi = 0; vi < variantCount; ++vi) {
        if (e17RollingExpired()) return best;
        for (int limit : limits) {
            if (e17RollingExpired()) return best;
            Plan plan = makePlan(task, variants[vi], limit);
            for (int g = 0; g < K; ++g) {
                if (e17RollingExpired()) return best;
                if (plan.peak > gpus[g].cap || plan.peakConc > B) continue;
                ll begin = earliestProfileFit(gpus[g], plan, (ll)currentT + 1);
                if (begin >= INF) continue;
                Candidate next;
                next.ok = true;
                next.completion = begin + plan.duration - 1;
                next.first = begin - task.arrival;
                ll nm = max(globalMakespan, next.completion), nf = max(globalMaxFirst, next.first);
                next.cost = (next.completion - task.arrival) + (nm - globalMakespan) + (nf - globalMaxFirst);
                auto [load, memory] = placementPressure(gpus[g], plan, begin);
                next.loadPressure = load;
                next.memoryPressure = memory;
                next.begin = begin;
                next.gpu = g;
                next.variant = variants[vi];
                next.plan = plan;
                if (betterCandidate(next, best)) best = std::move(next);
            }
        }
    }
    return best;
}

static Candidate fallbackCandidate(const Task &task, int currentT) {
    Candidate best;
    best.plan = makePlan(task, 3, 1);
    for (int g = 0; g < K; ++g) {
        if (best.plan.peak > gpus[g].cap || best.plan.peakConc > B) continue;
        ll begin = earliestProfileFit(gpus[g], best.plan, (ll)currentT + 1);
        if (begin >= INF) continue;
        if (!best.ok || begin < best.begin ||
            (begin == best.begin && capacities[g] < capacities[best.gpu])) {
            best.ok = true;
            best.gpu = g;
            best.begin = begin;
        }
    }
    if (!best.ok) {
        ll last = currentT;
        for (int g = 0; g < K; ++g) if (best.plan.peak <= gpus[g].cap && best.plan.peakConc <= B) {
            best.gpu = g;
            if (!gpus[g].events.empty()) last = max(last, gpus[g].events.rbegin()->first);
            break;
        }
        best.begin = max(last + 1, (ll)currentT + 1);
    }
    best.completion = best.begin + best.plan.duration - 1;
    best.first = best.begin - task.arrival;
    return best;
}

static void addPlanToCalendars(const Candidate &cand) {
    GPU &gpu = gpus[cand.gpu];
    for (const auto &[rt, ev] : cand.plan.events) {
        ll at = cand.begin + rt;
        Event &dst = gpu.events[at];
        dst.pos += ev.pos;
        dst.neg += ev.neg;
        dst.conc += ev.conc;
        gpu.totalDelta += ev.pos - ev.neg;
        gpu.totalConc += ev.conc;
        if (dst.empty()) gpu.events.erase(at);
    }
    gpu.stateCache.clear();
    gpu.rebuildIndex();
}

static void rebuildCalendars(const vector<Commit> &committed) {
    for (auto &gpu : gpus) gpu.clear();
    for (const auto &c : committed) addPlanToCalendars(c.cand);
}

static Candidate fastCandidate(const Task &task, int currentT) {
    Plan plan = makePlan(task, 0, B);
    int bestGpu = -1;
    ll bestBegin = INF, bestLast = INF;
    for (int g = 0; g < K; ++g) {
        if (plan.peak > gpus[g].cap) continue;
        ll last = gpus[g].events.empty() ? 0 : gpus[g].events.rbegin()->first;
        ll begin = max<ll>(currentT + 1, last);
        if (begin < bestBegin || (begin == bestBegin && last < bestLast)) {
            bestBegin = begin;
            bestLast = last;
            bestGpu = g;
        }
    }
    Candidate best;
    if (bestGpu >= 0) {
        best.ok = true;
        best.begin = bestBegin;
        best.gpu = bestGpu;
        best.variant = 0;
        best.plan = std::move(plan);
        best.completion = best.begin + best.plan.duration - 1;
        best.first = best.begin - task.arrival;
        ll nm = max(globalMakespan, best.completion), nf = max(globalMaxFirst, best.first);
        best.cost = (best.completion - task.arrival) + (nm - globalMakespan) + (nf - globalMaxFirst);
        return best;
    }
    return fallbackCandidate(task, currentT);
}

static void replan(vector<Task> &pending, vector<Candidate> &candidates, const vector<Commit> &committed, int currentT, bool sortPending) {
    rebuildCalendars(committed);
    ll savedMakespan = globalMakespan, savedMaxFirst = globalMaxFirst;
    if (sortPending) {
        sort(pending.begin(), pending.end(), [](const Task &a, const Task &b) {
            return e15AdmissionLess(a, b);
        });
    }
    candidates.assign(pending.size(), Candidate());
    bool expired = e17RollingExpired();
    for (int i = 0; i < (int)pending.size(); ++i) {
        Candidate best;
        if (!expired) best = evaluateTask(pending[i], currentT, e17SmallCaseTreeVariants);
        if (!best.ok) best = expired ? fastCandidate(pending[i], currentT) : fallbackCandidate(pending[i], currentT);
        candidates[i] = best;
        addPlanToCalendars(best);
        globalMakespan = max(globalMakespan, best.completion);
        globalMaxFirst = max(globalMaxFirst, best.first);
        expired = expired || e17RollingExpired();
    }
    globalMakespan = savedMakespan;
    globalMaxFirst = savedMaxFirst;
}

static void appendFast(vector<Task> &pending, vector<Candidate> &candidates, size_t oldPendingCount, int currentT) {
    ll savedMakespan = globalMakespan, savedMaxFirst = globalMaxFirst;
    for (const Candidate &cand : candidates) {
        globalMakespan = max(globalMakespan, cand.completion);
        globalMaxFirst = max(globalMaxFirst, cand.first);
    }
    for (size_t i = oldPendingCount; i < pending.size(); ++i) {
        const Task &task = pending[i];
        Plan plan = makePlan(task, 0, B);
        int bestGpu = -1;
        ll bestBegin = INF, bestLast = INF;
        for (int g = 0; g < K; ++g) {
            if (plan.peak > gpus[g].cap) continue;
            ll last = gpus[g].events.empty() ? 0 : gpus[g].events.rbegin()->first;
            ll begin = max<ll>(currentT + 1, last);
            if (begin < bestBegin || (begin == bestBegin && last < bestLast)) {
                bestBegin = begin;
                bestLast = last;
                bestGpu = g;
            }
        }
        Candidate best;
        if (bestGpu >= 0) {
            best.ok = true;
            best.begin = bestBegin;
            best.gpu = bestGpu;
            best.variant = 0;
            best.plan = std::move(plan);
            best.completion = best.begin + best.plan.duration - 1;
            best.first = best.begin - task.arrival;
            ll nm = max(globalMakespan, best.completion);
            ll nf = max(globalMaxFirst, best.first);
            best.cost = (best.completion - task.arrival) + (nm - globalMakespan) + (nf - globalMaxFirst);
        } else {
            best = fallbackCandidate(task, currentT);
        }
        candidates.push_back(best);
        addPlanToCalendars(best);
        globalMakespan = max(globalMakespan, best.completion);
        globalMaxFirst = max(globalMaxFirst, best.first);
    }
    globalMakespan = savedMakespan;
    globalMaxFirst = savedMaxFirst;
}

int rolling_main(int N, int K_, int B_) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    K = K_;
    B = B_;
    e17SmallCaseTreeVariants = N <= 16;
    capacities.resize(K); gpus.resize(K);
    for (int g = 0; g < K; ++g) { in >> capacities[g]; gpus[g].cap = capacities[g]; }

    vector<Task> pending;
    vector<Candidate> candidates;
    vector<Commit> committed;
    int arrived = 0;
    size_t pendingNodes = 0;
    bool dirty = true;
    bool fastMode = false;
    double cpuStart = (double)clock() / CLOCKS_PER_SEC;
    if (N <= 16 || N >= 35) {
        e17RollingDeadline = chrono::steady_clock::now() + chrono::milliseconds(650);
    } else {
        e17RollingDeadline = chrono::steady_clock::time_point::max();
    }
    while (true) {
        int t = 0, incoming = 0;
        if (!(in >> t >> incoming)) break;
        size_t oldPendingCount = pending.size();
        if (incoming > 0) {
            for (int j = 0; j < incoming; ++j) {
                Task task;
                in >> task.id >> task.n >> task.m;
                task.arrival = t;
                task.dur.resize(task.n);
                for (int &x : task.dur) in >> x;
                task.edges.resize(task.m);
                task.pred.assign(task.n, {}); task.succ.assign(task.n, {});
                for (Edge &e : task.edges) {
                    in >> e.u >> e.v >> e.size; --e.u; --e.v;
                    task.pred[e.v].push_back(e.u); task.succ[e.u].push_back(e.v);
                }
                computeCriticalPath(task);
                pendingNodes += task.n;
                pending.push_back(std::move(task));
                ++arrived;
            }
            if (!fastMode && ((double)clock() / CLOCKS_PER_SEC - cpuStart > 0.50 || (pendingNodes > 400 && pendingNodes * 2 > pending.size() * 80) || pending.size() > 24)) {
                fastMode = true;
                dirty = false;
            }
            if (fastMode) {
                appendFast(pending, candidates, oldPendingCount, t);
                dirty = false;
            } else {
                replan(pending, candidates, committed, t, true);
                dirty = false;
            }
        }
        if (dirty && !fastMode) {
            replan(pending, candidates, committed, t, false);
            dirty = false;
        }

        if (arrived == N) {
            vector<array<int, 4>> decisions;
            for (int i = 0; i < (int)pending.size(); ++i) {
                const Task &task = pending[i];
                const Candidate &cand = candidates[i];
                for (int v = 0; v < task.n; ++v) {
                    decisions.push_back({task.id, v + 1, (int)(cand.begin + cand.plan.start[v]), cand.gpu + 1});
                }
            }
            cout << decisions.size() << '\n';
            for (auto &d : decisions) cout << d[0] << ' ' << d[1] << ' ' << d[2] << ' ' << d[3] << '\n';
            cout.flush();
            break;
        }

        vector<array<int, 4>> decisions;
        size_t kept = 0;
        for (size_t i = 0; i < pending.size(); ++i) {
            if (candidates[i].begin <= t + 1) {
                const Task &task = pending[i];
                const Candidate &cand = candidates[i];
                for (int v = 0; v < task.n; ++v) decisions.push_back({task.id, v + 1, (int)(cand.begin + cand.plan.start[v]), cand.gpu + 1});
                committed.push_back({task.id, task.n, cand});
                pendingNodes -= task.n;
                globalMakespan = max(globalMakespan, cand.completion);
                globalMaxFirst = max(globalMaxFirst, cand.first);
                if (!fastMode && pendingNodes <= 160 && pending.size() <= 12) dirty = true;
            } else {
                if (kept != i) {
                    pending[kept] = std::move(pending[i]);
                    candidates[kept] = std::move(candidates[i]);
                }
                ++kept;
            }
        }
        if (kept != pending.size()) {
            pending.resize(kept);
            candidates.resize(kept);
        }
        cout << decisions.size() << '\n';
        for (auto &d : decisions) cout << d[0] << ' ' << d[1] << ' ' << d[2] << ' ' << d[3] << '\n';
        cout.flush();
        if (arrived == N && pending.empty()) break;
    }
    return 0;
}
}

namespace e22 {

using ll = long long;
static constexpr ll INF = (1LL << 60);

struct PlanOption {
    rolling::Plan plan;
    int variant = 0;
    int limit = 0;
};

struct Placement {
    int task = -1;
    int gpu = -1;
    const PlanOption *option = nullptr;
    ll begin = INF;
    ll completion = INF;
    ll first = INF;
    bool operator==(const Placement &other) const {
        return task == other.task && gpu == other.gpu && option == other.option &&
               begin == other.begin && completion == other.completion && first == other.first;
    }
};

struct BeamState {
    vector<Placement> placed;
    vector<unsigned char> used;
    vector<rolling::GPU> gpus;
    ll sumCompletion = 0;
    ll makespan = 0;
    ll maxFirst = 0;
    ll score = INF;
};

static chrono::steady_clock::time_point searchDeadline;

static bool searchExpired() {
    return chrono::steady_clock::now() >= searchDeadline;
}

static ll exactValue(const vector<rolling::Task> &pending, const vector<rolling::Candidate> &candidates) {
    ll sumCompletion = 0, makespan = rolling::globalMakespan, maxFirst = rolling::globalMaxFirst;
    for (size_t i = 0; i < pending.size(); ++i) {
        const rolling::Candidate &cand = candidates[i];
        sumCompletion += cand.completion - pending[i].arrival;
        makespan = max(makespan, cand.completion);
        maxFirst = max(maxFirst, cand.first);
    }
    return sumCompletion + makespan + maxFirst;
}

static vector<vector<PlanOption>> buildPlanOptions(const vector<rolling::Task> &pending) {
    vector<vector<PlanOption>> options(pending.size());
    for (size_t ti = 0; ti < pending.size(); ++ti) {
        if (searchExpired()) return {};
        const rolling::Task &task = pending[ti];
        bool dense = task.n >= 200 || task.m >= 600;
        static constexpr int smallVariants[] = {0, 1, 2, 3, 4, 5, 6, 7};
        static constexpr int denseVariants[] = {0, 3, 6};
        static constexpr int smallTreeVariants[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
        static constexpr int denseTreeVariants[] = {0, 3, 6, 8, 9};
        const int *variants = dense ? denseVariants : smallVariants;
        int variantCount = dense ? 3 : 8;
        bool usefulTree = task.tree.isTree && task.tree.maxBranchWidth >= 2 &&
            (int)task.succ[task.tree.root].size() < task.n - 1;
        if (rolling::e17SmallCaseTreeVariants && usefulTree) {
            variants = dense ? denseTreeVariants : smallTreeVariants;
            variantCount = dense ? 5 : 10;
        }
        vector<int> limits{1};
        while (limits.back() * 2 < rolling::B) limits.push_back(limits.back() * 2);
        if (limits.back() != rolling::B) limits.push_back(rolling::B);
        set<vector<int>> seen;
        for (int vi = 0; vi < variantCount; ++vi) {
            for (int limit : limits) {
                if (searchExpired()) return {};
                rolling::Plan plan = rolling::makePlan(task, variants[vi], limit);
                if (!seen.insert(plan.start).second) continue;
                options[ti].push_back({std::move(plan), variants[vi], limit});
            }
        }
        sort(options[ti].begin(), options[ti].end(), [](const PlanOption &a, const PlanOption &b) {
            if (a.plan.duration != b.plan.duration) return a.plan.duration < b.plan.duration;
            if (a.plan.peak != b.plan.peak) return a.plan.peak < b.plan.peak;
            if (a.plan.peakConc != b.plan.peakConc) return a.plan.peakConc < b.plan.peakConc;
            if (a.variant != b.variant) return a.variant < b.variant;
            return a.limit < b.limit;
        });
    }
    return options;
}

static void addPlan(rolling::GPU &gpu, const rolling::Plan &plan, ll begin) {
    for (const auto &[rt, ev] : plan.events) {
        ll at = begin + rt;
        rolling::Event &dst = gpu.events[at];
        dst.pos += ev.pos;
        dst.neg += ev.neg;
        dst.conc += ev.conc;
        gpu.totalDelta += ev.pos - ev.neg;
        gpu.totalConc += ev.conc;
        if (dst.empty()) gpu.events.erase(at);
    }
    gpu.stateCache.clear();
    gpu.rebuildIndex();
}

static ll lowerBound(const vector<rolling::Task> &pending,
                     const vector<ll> &minDuration,
                     const BeamState &state, int now) {
    ll sumCompletion = state.sumCompletion;
    ll makespan = state.makespan, maxFirst = state.maxFirst;
    for (size_t i = 0; i < pending.size(); ++i) {
        if (state.used[i]) continue;
        ll completion = now + minDuration[i];
        ll first = (ll)now + 1 - pending[i].arrival;
        sumCompletion += completion - pending[i].arrival;
        makespan = max(makespan, completion);
        maxFirst = max(maxFirst, first);
    }
    return sumCompletion + makespan + maxFirst;
}

struct Choice {
    Placement placement;
    ll cost = INF;
    ll loadPressure = 0;
    ll memoryPressure = 0;
};

static bool makeChoices(const vector<rolling::Task> &pending,
                        const vector<vector<PlanOption>> &options,
                        BeamState &state, int taskIndex, int now,
                        vector<Choice> &selected) {
    const rolling::Task &task = pending[taskIndex];
    vector<Choice> all;
    for (size_t oi = 0; oi < options[taskIndex].size(); ++oi) {
        const PlanOption &option = options[taskIndex][oi];
        for (int g = 0; g < rolling::K; ++g) {
            if (searchExpired()) return false;
            rolling::GPU &gpu = state.gpus[g];
            if (option.plan.peak > gpu.cap || option.plan.peakConc > rolling::B) continue;
            ll begin = rolling::earliestProfileFit(gpu, option.plan, (ll)now + 1);
            if (begin >= INF) continue;
            Placement placement;
            placement.task = taskIndex;
            placement.gpu = g;
            placement.option = &option;
            placement.begin = begin;
            placement.completion = begin + option.plan.duration - 1;
            placement.first = begin - task.arrival;
            ll nm = max(state.makespan, placement.completion);
            ll nf = max(state.maxFirst, placement.first);
            auto [load, memory] = rolling::placementPressure(gpu, option.plan, begin);
            all.push_back({placement, (placement.completion - task.arrival) +
                           (nm - state.makespan) + (nf - state.maxFirst), load, memory});
        }
    }
    sort(all.begin(), all.end(), [](const Choice &a, const Choice &b) {
        if (a.cost != b.cost) return a.cost < b.cost;
        if (a.loadPressure != b.loadPressure) return a.loadPressure < b.loadPressure;
        if (a.memoryPressure != b.memoryPressure) return a.memoryPressure < b.memoryPressure;
        if (a.placement.completion != b.placement.completion)
            return a.placement.completion < b.placement.completion;
        if (a.placement.begin != b.placement.begin) return a.placement.begin < b.placement.begin;
        if (a.placement.gpu != b.placement.gpu) return a.placement.gpu < b.placement.gpu;
        return a.placement.option->variant < b.placement.option->variant;
    });
    vector<char> used(rolling::K, 0);
    for (const Choice &choice : all) {
        int g = choice.placement.gpu;
        if (used[g]) continue;
        used[g] = 1;
        selected.push_back(choice);
    }
    int extra = rolling::K <= 4 ? 3 : 2;
    for (const Choice &choice : all) {
        if ((int)selected.size() >= rolling::K + extra) break;
        bool duplicate = false;
        for (const Choice &kept : selected) {
            if (kept.placement.gpu == choice.placement.gpu &&
                kept.placement.option == choice.placement.option) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) selected.push_back(choice);
    }
    return true;
}

static bool beamSearch(const vector<rolling::Task> &pending, int now, int width,
                       vector<rolling::Candidate> &bestCandidates) {
    vector<vector<PlanOption>> options = buildPlanOptions(pending);
    if (options.empty()) return false;
    vector<ll> minDuration(pending.size(), INF);
    for (size_t i = 0; i < pending.size(); ++i) {
        for (const PlanOption &option : options[i]) minDuration[i] = min(minDuration[i], option.plan.duration);
        if (minDuration[i] >= INF) return false;
    }

    BeamState root;
    root.placed.resize(pending.size());
    root.used.assign(pending.size(), 0);
    root.gpus = rolling::gpus;
    root.makespan = rolling::globalMakespan;
    root.maxFirst = rolling::globalMaxFirst;
    root.score = lowerBound(pending, minDuration, root, now);
    vector<BeamState> beam{std::move(root)};

    for (size_t depth = 0; depth < pending.size(); ++depth) {
        vector<BeamState> children;
        for (BeamState &parent : beam) {
            for (size_t ti = 0; ti < pending.size(); ++ti) {
                if (parent.used[ti]) continue;
                if (searchExpired()) return false;
                vector<Choice> choices;
                if (!makeChoices(pending, options, parent, (int)ti, now, choices)) return false;
                for (const Choice &choice : choices) {
                    if (searchExpired()) return false;
                    BeamState child = parent;
                    addPlan(child.gpus[choice.placement.gpu], choice.placement.option->plan,
                            choice.placement.begin);
                    child.placed[ti] = choice.placement;
                    child.used[ti] = 1;
                    child.sumCompletion += choice.placement.completion - pending[ti].arrival;
                    child.makespan = max(child.makespan, choice.placement.completion);
                    child.maxFirst = max(child.maxFirst, choice.placement.first);
                    child.score = lowerBound(pending, minDuration, child, now);
                    children.push_back(std::move(child));
                }
            }
        }
        if (children.empty()) return false;
        sort(children.begin(), children.end(), [](const BeamState &a, const BeamState &b) {
            if (a.score != b.score) return a.score < b.score;
            if (a.makespan != b.makespan) return a.makespan < b.makespan;
            if (a.maxFirst != b.maxFirst) return a.maxFirst < b.maxFirst;
            if (a.sumCompletion != b.sumCompletion) return a.sumCompletion < b.sumCompletion;
            return a.used < b.used;
        });
        beam.clear();
        vector<int> perMask(1 << pending.size(), 0);
        for (const BeamState &child : children) {
            int mask = 0;
            for (size_t i = 0; i < child.used.size(); ++i)
                if (child.used[i]) mask |= 1 << i;
            if (perMask[mask] >= 2) continue;
            ++perMask[mask];
            beam.push_back(child);
            if ((int)beam.size() >= width) break;
        }
        if ((int)beam.size() < width) {
            for (const BeamState &child : children) {
                bool present = false;
                for (const BeamState &kept : beam) {
                    if (kept.used == child.used && kept.placed == child.placed) { present = true; break; }
                }
                if (present) continue;
                beam.push_back(child);
                if ((int)beam.size() >= width) break;
            }
        }
    }

    const BeamState *best = nullptr;
    ll bestValue = INF;
    for (const BeamState &state : beam) {
        ll value = state.sumCompletion + state.makespan + state.maxFirst;
        if (!best || value < bestValue) {
            best = &state;
            bestValue = value;
        }
    }
    if (!best) return false;
    bestCandidates.assign(pending.size(), rolling::Candidate());
    for (size_t i = 0; i < pending.size(); ++i) {
        const Placement &p = best->placed[i];
        if (!p.option) return false;
        rolling::Candidate cand;
        cand.ok = true;
        cand.begin = p.begin;
        cand.completion = p.completion;
        cand.first = p.first;
        cand.gpu = p.gpu;
        cand.variant = p.option->variant;
        cand.plan = p.option->plan;
        ll nm = max(rolling::globalMakespan, p.completion);
        ll nf = max(rolling::globalMaxFirst, p.first);
        cand.cost = (p.completion - pending[i].arrival) +
                    (nm - rolling::globalMakespan) + (nf - rolling::globalMaxFirst);
        bestCandidates[i] = std::move(cand);
    }
    return true;
}

static int e22Main(int N, int K_, int B_) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    rolling::K = K_;
    rolling::B = B_;
    rolling::e17SmallCaseTreeVariants = N <= 16;
    const auto started = chrono::steady_clock::now();
    searchDeadline = started + chrono::milliseconds(700);
    rolling::e17RollingDeadline = started + chrono::milliseconds(650);
    rolling::capacities.resize(K_);
    rolling::gpus.resize(K_);
    for (int g = 0; g < K_; ++g) {
        in >> rolling::capacities[g];
        rolling::gpus[g].cap = rolling::capacities[g];
    }

    vector<rolling::Task> pending;
    vector<rolling::Candidate> candidates;
    vector<rolling::Commit> committed;
    int arrived = 0;
    size_t pendingNodes = 0;
    bool dirty = true;
    bool fastMode = false;
    double cpuStart = (double)clock() / CLOCKS_PER_SEC;
    while (true) {
        int t = 0, incoming = 0;
        if (!(in >> t >> incoming)) break;
        size_t oldPendingCount = pending.size();
        if (incoming > 0) {
            for (int j = 0; j < incoming; ++j) {
                rolling::Task task;
                in >> task.id >> task.n >> task.m;
                task.arrival = t;
                task.dur.resize(task.n);
                for (int &x : task.dur) in >> x;
                task.edges.resize(task.m);
                task.pred.assign(task.n, {}); task.succ.assign(task.n, {});
                for (rolling::Edge &e : task.edges) {
                    in >> e.u >> e.v >> e.size; --e.u; --e.v;
                    task.pred[e.v].push_back(e.u); task.succ[e.u].push_back(e.v);
                }
                rolling::computeCriticalPath(task);
                pendingNodes += task.n;
                pending.push_back(std::move(task));
                ++arrived;
            }
            if (!fastMode && ((double)clock() / CLOCKS_PER_SEC - cpuStart > 0.50 ||
                (pendingNodes > 400 && pendingNodes * 2 > pending.size() * 80) || pending.size() > 24)) {
                fastMode = true;
                dirty = false;
            }
            if (fastMode) {
                rolling::appendFast(pending, candidates, oldPendingCount, t);
                dirty = false;
            } else {
                rolling::replan(pending, candidates, committed, t, true);
                dirty = false;
            }
        }
        if (dirty && !fastMode) {
            rolling::replan(pending, candidates, committed, t, false);
            dirty = false;
        }

        if (arrived == N) {
            if (!fastMode && !pending.empty() && !searchExpired()) {
                // Keep the online prefix and greedy result; refine only with
                // tasks that have actually arrived.
                vector<rolling::Candidate> greedy = candidates;
                ll greedyValue = exactValue(pending, greedy);
                rolling::rebuildCalendars(committed);
                int totalKernels = 0;
                for (const rolling::Task &task : pending) totalKernels += task.n;
                int width = totalKernels > 600 ? 4 : (totalKernels > 300 ? 8 : 16);
                vector<rolling::Candidate> refined;
                if (beamSearch(pending, t, width, refined)) {
                    if (exactValue(pending, refined) <= greedyValue) candidates = std::move(refined);
                }
            }
            vector<array<int, 4>> decisions;
            for (size_t i = 0; i < pending.size(); ++i) {
                const rolling::Task &task = pending[i];
                const rolling::Candidate &cand = candidates[i];
                for (int v = 0; v < task.n; ++v) {
                    decisions.push_back({task.id, v + 1, (int)(cand.begin + cand.plan.start[v]), cand.gpu + 1});
                }
            }
            cout << decisions.size() << '\n';
            for (auto &d : decisions) cout << d[0] << ' ' << d[1] << ' ' << d[2] << ' ' << d[3] << '\n';
            cout.flush();
            break;
        }

        vector<array<int, 4>> decisions;
        size_t kept = 0;
        for (size_t i = 0; i < pending.size(); ++i) {
            if (candidates[i].begin <= t + 1) {
                const rolling::Task &task = pending[i];
                const rolling::Candidate &cand = candidates[i];
                for (int v = 0; v < task.n; ++v)
                    decisions.push_back({task.id, v + 1, (int)(cand.begin + cand.plan.start[v]), cand.gpu + 1});
                committed.push_back({task.id, task.n, cand});
                pendingNodes -= task.n;
                rolling::globalMakespan = max(rolling::globalMakespan, cand.completion);
                rolling::globalMaxFirst = max(rolling::globalMaxFirst, cand.first);
                if (!fastMode && pendingNodes <= 160 && pending.size() <= 12) dirty = true;
            } else {
                if (kept != i) {
                    pending[kept] = std::move(pending[i]);
                    candidates[kept] = std::move(candidates[i]);
                }
                ++kept;
            }
        }
        if (kept != pending.size()) {
            pending.resize(kept);
            candidates.resize(kept);
        }
        cout << decisions.size() << '\n';
        for (auto &d : decisions) cout << d[0] << ' ' << d[1] << ' ' << d[2] << ' ' << d[3] << '\n';
        cout.flush();
        if (arrived == N && pending.empty()) break;
    }
    return 0;
}

}

namespace e23 {

using ll = long long;
static constexpr ll INF = (1LL << 60);

static chrono::steady_clock::time_point searchDeadline;

static bool searchExpired() {
    return chrono::steady_clock::now() >= searchDeadline;
}

static ll exactValue(const vector<rolling::Task> &pending,
                     const vector<rolling::Candidate> &candidates) {
    ll sumCompletion = 0;
    ll makespan = rolling::globalMakespan;
    ll maxFirst = rolling::globalMaxFirst;
    for (size_t i = 0; i < pending.size(); ++i) {
        const rolling::Candidate &cand = candidates[i];
        sumCompletion += cand.completion - pending[i].arrival;
        makespan = max(makespan, cand.completion);
        maxFirst = max(maxFirst, cand.first);
    }
    return sumCompletion + makespan + maxFirst;
}

struct ExactChoice {
    e22::Placement placement;
    ll cost = INF;
    ll loadPressure = 0;
    ll memoryPressure = 0;
};

static vector<ExactChoice> makeExactChoices(const vector<rolling::Task> &pending,
                                            const vector<vector<e22::PlanOption>> &options,
                                            e22::BeamState &state, int taskIndex, int now) {
    const rolling::Task &task = pending[taskIndex];
    vector<ExactChoice> all;
    for (size_t oi = 0; oi < options[taskIndex].size(); ++oi) {
        const e22::PlanOption &option = options[taskIndex][oi];
        for (int g = 0; g < rolling::K; ++g) {
            if (searchExpired()) return {};
            rolling::GPU &gpu = state.gpus[g];
            if (option.plan.peak > gpu.cap || option.plan.peakConc > rolling::B) continue;
            ll begin = rolling::earliestProfileFit(gpu, option.plan, (ll)now + 1);
            if (begin >= INF) continue;
            e22::Placement placement;
            placement.task = taskIndex;
            placement.gpu = g;
            placement.option = &option;
            placement.begin = begin;
            placement.completion = begin + option.plan.duration - 1;
            placement.first = begin - task.arrival;
            ll nm = max(state.makespan, placement.completion);
            ll nf = max(state.maxFirst, placement.first);
            auto [load, memory] = rolling::placementPressure(gpu, option.plan, begin);
            all.push_back({placement, (placement.completion - task.arrival) +
                          (nm - state.makespan) + (nf - state.maxFirst), load, memory});
        }
    }
    sort(all.begin(), all.end(), [](const ExactChoice &a, const ExactChoice &b) {
        if (a.cost != b.cost) return a.cost < b.cost;
        if (a.placement.completion != b.placement.completion)
            return a.placement.completion < b.placement.completion;
        if (a.placement.begin != b.placement.begin) return a.placement.begin < b.placement.begin;
        if (a.loadPressure != b.loadPressure) return a.loadPressure < b.loadPressure;
        if (a.memoryPressure != b.memoryPressure) return a.memoryPressure < b.memoryPressure;
        if (a.placement.option->variant != b.placement.option->variant)
            return a.placement.option->variant < b.placement.option->variant;
        return a.placement.option->limit < b.placement.option->limit;
    });
    return all;
}

struct ExactSearch {
    const vector<rolling::Task> &pending;
    const vector<vector<e22::PlanOption>> &options;
    const vector<ll> &minDuration;
    vector<int> taskOrder;
    int now = 0;
    ll bestValue = INF;
    uint64_t nodes = 0;
    bool haveBest = false;
    bool completed = true;
    e22::BeamState bestState;

    ExactSearch(const vector<rolling::Task> &tasks,
                const vector<vector<e22::PlanOption>> &plans,
                const vector<ll> &durations, int currentT, ll incumbent)
        : pending(tasks), options(plans), minDuration(durations), now(currentT),
          bestValue(incumbent) {
        taskOrder.resize(pending.size());
        iota(taskOrder.begin(), taskOrder.end(), 0);
        stable_sort(taskOrder.begin(), taskOrder.end(), [&](int a, int b) {
            if (minDuration[a] != minDuration[b]) return minDuration[a] < minDuration[b];
            if (pending[a].criticalPath != pending[b].criticalPath)
                return pending[a].criticalPath < pending[b].criticalPath;
            return pending[a].id < pending[b].id;
        });
    }

    void dfs(e22::BeamState state, int depth) {
        if (searchExpired() || ++nodes > 2000000ULL) {
            completed = false;
            return;
        }
        if (depth == (int)pending.size()) {
            ll value = state.sumCompletion + state.makespan + state.maxFirst;
            if (value < bestValue) {
                bestValue = value;
                bestState = std::move(state);
                haveBest = true;
            }
            return;
        }
        if (e22::lowerBound(pending, minDuration, state, now) >= bestValue) return;
        for (int ti : taskOrder) {
            if (state.used[ti]) continue;
            vector<ExactChoice> choices = makeExactChoices(pending, options, state, ti, now);
            for (const ExactChoice &choice : choices) {
                if (searchExpired()) {
                    completed = false;
                    return;
                }
                e22::BeamState child = state;
                e22::addPlan(child.gpus[choice.placement.gpu],
                             choice.placement.option->plan, choice.placement.begin);
                child.placed[ti] = choice.placement;
                child.used[ti] = 1;
                child.sumCompletion += choice.placement.completion - pending[ti].arrival;
                child.makespan = max(child.makespan, choice.placement.completion);
                child.maxFirst = max(child.maxFirst, choice.placement.first);
                child.score = e22::lowerBound(pending, minDuration, child, now);
                if (child.score >= bestValue) continue;
                dfs(std::move(child), depth + 1);
                if (!completed) return;
            }
        }
    }
};

static bool materialize(const e22::BeamState &state, const vector<rolling::Task> &pending,
                        vector<rolling::Candidate> &candidates) {
    candidates.assign(pending.size(), rolling::Candidate());
    for (size_t i = 0; i < pending.size(); ++i) {
        const e22::Placement &p = state.placed[i];
        if (!p.option) return false;
        rolling::Candidate cand;
        cand.ok = true;
        cand.begin = p.begin;
        cand.completion = p.completion;
        cand.first = p.first;
        cand.gpu = p.gpu;
        cand.variant = p.option->variant;
        cand.plan = p.option->plan;
        ll nm = max(rolling::globalMakespan, p.completion);
        ll nf = max(rolling::globalMaxFirst, p.first);
        cand.cost = (p.completion - pending[i].arrival) +
                    (nm - rolling::globalMakespan) + (nf - rolling::globalMaxFirst);
        candidates[i] = std::move(cand);
    }
    return true;
}

static bool exactSearch(const vector<rolling::Task> &pending, int now, ll incumbent,
                        vector<rolling::Candidate> &bestCandidates, bool &completed) {
    vector<vector<e22::PlanOption>> options = e22::buildPlanOptions(pending);
    if (options.empty()) {
        completed = false;
        return false;
    }
    vector<ll> minDuration(pending.size(), INF);
    for (size_t i = 0; i < pending.size(); ++i) {
        for (const e22::PlanOption &option : options[i])
            minDuration[i] = min(minDuration[i], option.plan.duration);
        if (minDuration[i] >= INF) {
            completed = true;
            return false;
        }
    }
    e22::BeamState root;
    root.placed.resize(pending.size());
    root.used.assign(pending.size(), 0);
    root.gpus = rolling::gpus;
    root.makespan = rolling::globalMakespan;
    root.maxFirst = rolling::globalMaxFirst;
    root.score = e22::lowerBound(pending, minDuration, root, now);
    ExactSearch search(pending, options, minDuration, now, incumbent);
    search.dfs(std::move(root), 0);
    completed = search.completed;
    return search.haveBest && materialize(search.bestState, pending, bestCandidates);
}

static int e23Main(int N, int K_, int B_) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    rolling::K = K_;
    rolling::B = B_;
    rolling::e17SmallCaseTreeVariants = N <= 16;
    const auto started = chrono::steady_clock::now();
    searchDeadline = started + chrono::milliseconds(650);
    e22::searchDeadline = searchDeadline;
    rolling::e17RollingDeadline = started + chrono::milliseconds(600);
    rolling::capacities.resize(K_);
    rolling::gpus.resize(K_);
    for (int g = 0; g < K_; ++g) {
        in >> rolling::capacities[g];
        rolling::gpus[g].cap = rolling::capacities[g];
    }

    vector<rolling::Task> pending;
    vector<rolling::Candidate> candidates;
    vector<rolling::Commit> committed;
    int arrived = 0;
    size_t pendingNodes = 0;
    bool dirty = true;
    bool fastMode = false;
    double cpuStart = (double)clock() / CLOCKS_PER_SEC;
    while (true) {
        int t = 0, incoming = 0;
        if (!(in >> t >> incoming)) break;
        size_t oldPendingCount = pending.size();
        if (incoming > 0) {
            for (int j = 0; j < incoming; ++j) {
                rolling::Task task;
                in >> task.id >> task.n >> task.m;
                task.arrival = t;
                task.dur.resize(task.n);
                for (int &x : task.dur) in >> x;
                task.edges.resize(task.m);
                task.pred.assign(task.n, {}); task.succ.assign(task.n, {});
                for (rolling::Edge &e : task.edges) {
                    in >> e.u >> e.v >> e.size; --e.u; --e.v;
                    task.pred[e.v].push_back(e.u); task.succ[e.u].push_back(e.v);
                }
                rolling::computeCriticalPath(task);
                pendingNodes += task.n;
                pending.push_back(std::move(task));
                ++arrived;
            }
            if (!fastMode && ((double)clock() / CLOCKS_PER_SEC - cpuStart > 0.50 ||
                (pendingNodes > 400 && pendingNodes * 2 > pending.size() * 80) ||
                pending.size() > 24)) {
                fastMode = true;
                dirty = false;
            }
            if (fastMode) {
                rolling::appendFast(pending, candidates, oldPendingCount, t);
                dirty = false;
            } else {
                rolling::replan(pending, candidates, committed, t, true);
                dirty = false;
            }
        }
        if (dirty && !fastMode) {
            rolling::replan(pending, candidates, committed, t, false);
            dirty = false;
        }

        if (arrived == N) {
            if (!fastMode && !pending.empty() && !searchExpired()) {
                vector<rolling::Candidate> greedy = candidates;
                ll greedyValue = exactValue(pending, greedy);
                rolling::rebuildCalendars(committed);
                vector<rolling::Candidate> refined;
                bool haveRefined = false;
                if (pending.size() <= 6) {
                    bool completed = true;
                    haveRefined = exactSearch(pending, t, greedyValue, refined, completed);
                    if (!completed && !haveRefined && !searchExpired()) {
                        int totalKernels = 0;
                        for (const rolling::Task &task : pending) totalKernels += task.n;
                        int width = totalKernels > 600 ? 4 : (totalKernels > 300 ? 8 : 32);
                        haveRefined = e22::beamSearch(pending, t, width, refined);
                    }
                } else {
                    int totalKernels = 0;
                    for (const rolling::Task &task : pending) totalKernels += task.n;
                    int width = totalKernels > 600 ? 4 : (totalKernels > 300 ? 8 : 32);
                    haveRefined = e22::beamSearch(pending, t, width, refined);
                }
                if (haveRefined && exactValue(pending, refined) < greedyValue)
                    candidates = std::move(refined);
            }
            vector<array<int, 4>> decisions;
            for (size_t i = 0; i < pending.size(); ++i) {
                const rolling::Task &task = pending[i];
                const rolling::Candidate &cand = candidates[i];
                for (int v = 0; v < task.n; ++v) {
                    decisions.push_back({task.id, v + 1, (int)(cand.begin + cand.plan.start[v]),
                                         cand.gpu + 1});
                }
            }
            cout << decisions.size() << '\n';
            for (auto &d : decisions) cout << d[0] << ' ' << d[1] << ' ' << d[2] << ' ' << d[3] << '\n';
            cout.flush();
            break;
        }

        vector<array<int, 4>> decisions;
        size_t kept = 0;
        for (size_t i = 0; i < pending.size(); ++i) {
            if (candidates[i].begin <= t + 1) {
                const rolling::Task &task = pending[i];
                const rolling::Candidate &cand = candidates[i];
                for (int v = 0; v < task.n; ++v)
                    decisions.push_back({task.id, v + 1, (int)(cand.begin + cand.plan.start[v]),
                                         cand.gpu + 1});
                committed.push_back({task.id, task.n, cand});
                pendingNodes -= task.n;
                rolling::globalMakespan = max(rolling::globalMakespan, cand.completion);
                rolling::globalMaxFirst = max(rolling::globalMaxFirst, cand.first);
                if (!fastMode && pendingNodes <= 160 && pending.size() <= 12) dirty = true;
            } else {
                if (kept != i) {
                    pending[kept] = std::move(pending[i]);
                    candidates[kept] = std::move(candidates[i]);
                }
                ++kept;
            }
        }
        if (kept != pending.size()) {
            pending.resize(kept);
            candidates.resize(kept);
        }
        cout << decisions.size() << '\n';
        for (auto &d : decisions) cout << d[0] << ' ' << d[1] << ' ' << d[2] << ' ' << d[3] << '\n';
        cout.flush();
        if (arrived == N && pending.empty()) break;
    }
    return 0;
}

}


namespace offline {

using ll = long long;
using ld = long double;

struct Edge {
    int u = 0, v = 0;
    ll size = 0;
};

struct Node {
    int task = 0, local = 0, dur = 0, crit = 0;
    ll outSum = 0;
    vector<int> pred, succ, inEdges;
};

struct Task {
    int id = 0, begin = 0, end = 0;
    ll totalTensor = 0, sumDur = 0, sinkSum = 0;
    int crit = 0;
};

struct Problem {
    int n = 0, k = 0, b = 0;
    vector<ll> cap;
    vector<Task> tasks;
    vector<Node> nodes;
    vector<Edge> edges;
};

static Problem readProblem(int N_, int K_, int B_) {
    Problem p;
    int now = 0, incoming = 0;
    p.n = N_; p.k = K_; p.b = B_;
    p.cap.resize(p.k);
    for (ll &x : p.cap) in >> x;
    if (!(in >> now >> incoming) || now != 0 || incoming != p.n) {
        throw runtime_error("offline_agent expects every task at time 0");
    }
    p.tasks.reserve(p.n);
    for (int ti = 0; ti < p.n; ++ti) {
        int id = 0, nv = 0, ne = 0;
        in >> id >> nv >> ne;
        Task t;
        t.id = id;
        t.begin = (int)p.nodes.size();
        t.end = t.begin + nv;
        vector<int> dur(nv);
        for (int &x : dur) in >> x;
        vector<Edge> localEdges(ne);
        for (Edge &e : localEdges) {
            in >> e.u >> e.v >> e.size;
            --e.u;
            --e.v;
        }
        p.nodes.resize(t.end);
        for (int v = 0; v < nv; ++v) {
            Node &node = p.nodes[t.begin + v];
            node.task = ti;
            node.local = v;
            node.dur = dur[v];
            t.sumDur += dur[v];
        }
        for (const Edge &e : localEdges) {
            Edge ge{e.u + t.begin, e.v + t.begin, e.size};
            p.edges.push_back(ge);
            p.nodes[ge.u].succ.push_back(ge.v);
            p.nodes[ge.v].pred.push_back(ge.u);
            p.nodes[ge.v].inEdges.push_back((int)p.edges.size() - 1);
            p.nodes[ge.u].outSum += e.size;
            t.totalTensor += e.size;
        }
        for (int v = nv - 1; v >= 0; --v) {
            Node &node = p.nodes[t.begin + v];
            int tail = 0;
            for (int w : node.succ) tail = max(tail, p.nodes[w].crit);
            node.crit = node.dur + tail;
            t.crit = max(t.crit, node.crit);
        }
        for (const Edge &e : localEdges) {
            if (p.nodes[e.u + t.begin].succ.empty()) t.sinkSum += e.size;
        }
        p.tasks.push_back(t);
    }
    return p;
}

struct Schedule {
    vector<int> start, gpu;
    ll value = LLONG_MAX, sumCompletion = 0, makespan = 0, maxFirst = 0;
};

static void evaluate(const Problem &p, Schedule &s) {
    s.sumCompletion = 0;
    s.makespan = 0;
    s.maxFirst = 0;
    for (const Task &t : p.tasks) {
        ll completion = LLONG_MIN;
        int first = INT_MAX;
        for (int i = t.begin; i < t.end; ++i) {
            completion = max(completion, (ll)s.start[i] + p.nodes[i].dur - 1);
            first = min(first, s.start[i]);
        }
        s.sumCompletion += completion;
        s.makespan = max(s.makespan, completion);
        s.maxFirst = max(s.maxFirst, (ll)first);
    }
    s.value = s.sumCompletion + s.makespan + s.maxFirst;
}

static bool validateSchedule(const Problem &p, Schedule &s) {
    int total = (int)p.nodes.size();
    if ((int)s.start.size() != total || (int)s.gpu.size() != total) return false;
    ll tmax = 0;
    for (const Node &node : p.nodes) tmax += node.dur;
    for (int i = 0; i < total; ++i) {
        if (s.start[i] <= 0 || s.start[i] > tmax) return false;
        if (s.gpu[i] < 0 || s.gpu[i] >= p.k) return false;
    }
    for (const Edge &e : p.edges) {
        if (s.start[e.u] + p.nodes[e.u].dur > s.start[e.v]) return false;
    }
    struct Event {
        ll time, pos = 0, neg = 0;
        int dc = 0;
        bool operator<(const Event &other) const { return time < other.time; }
    };
    vector<vector<Event>> events(p.k);
    for (int i = 0; i < total; ++i) {
        int g = s.gpu[i];
        events[g].push_back({s.start[i], 0, 0, 1});
        events[g].push_back({(ll)s.start[i] + p.nodes[i].dur, 0, 0, -1});
    }
    for (const Edge &e : p.edges) {
        int gu = s.gpu[e.u], gv = s.gpu[e.v];
        ll su = s.start[e.u], sv = s.start[e.v];
        ll fv = (ll)sv + p.nodes[e.v].dur - 1;
        if (gu == gv) {
            events[gu].push_back({su, e.size, 0, 0});
            events[gu].push_back({fv, 0, e.size, 0});
        } else {
            events[gu].push_back({su, e.size, 0, 0});
            events[gu].push_back({sv, 0, e.size, 0});
            events[gv].push_back({sv, e.size, 0, 0});
            events[gv].push_back({fv, 0, e.size, 0});
        }
    }
    for (int g = 0; g < p.k; ++g) {
        auto &ev = events[g];
        sort(ev.begin(), ev.end());
        ll mem = 0;
        int conc = 0;
        for (size_t i = 0; i < ev.size();) {
            size_t j = i;
            ll pos = 0, neg = 0;
            int dc = 0;
            while (j < ev.size() && ev[j].time == ev[i].time) {
                pos += ev[j].pos;
                neg += ev[j].neg;
                dc += ev[j].dc;
                ++j;
            }
            mem += pos;
            conc += dc;
            if (mem < 0 || mem > p.cap[g] || conc < 0 || conc > p.b) return false;
            mem -= neg;
            if (mem < 0 || mem > p.cap[g]) return false;
            i = j;
        }
    }
    evaluate(p, s);
    return true;
}

struct Config {
    int priority = 0, gpuMode = 0;
    bool freshFirst = false;
    double jitter = 0.0;
    double gpuJitter = 0.0;
    uint64_t seed = 0;
    const vector<int> *hint = nullptr;
    const vector<int> *startHint = nullptr;
};

static uint64_t mix64(uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

static ld randomSigned(uint64_t seed, int node) {
    uint64_t x = mix64(seed ^ (0xd1b54a32d192ed03ULL * (uint64_t)(node + 1)));
    return (ld)(x >> 11) * (2.0L / 9007199254740992.0L) - 1.0L;
}

struct Release {
    ll time;
    int gpu;
    ll amount;
    bool operator>(const Release &other) const { return time > other.time; }
};

struct Simulation {
    bool ok = false;
    Schedule schedule;
};

static Simulation simulate(const Problem &p, const Config &cfg, chrono::steady_clock::time_point deadline,
                           const Schedule *prefix = nullptr, int prefixEnd = 0,
                           const vector<unsigned char> *freeTasks = nullptr) {
    Simulation result;
    int total = (int)p.nodes.size();
    Schedule &s = result.schedule;
    s.start.assign(total, -1);
    s.gpu.assign(total, -1);
    vector<int> prefixTimes;
    if (prefix) {
        for (int i = 0; i < total; ++i) {
            bool destroyed = freeTasks && (*freeTasks)[p.nodes[i].task];
            if (!destroyed && prefix->start[i] <= prefixEnd) prefixTimes.push_back(prefix->start[i]);
        }
        sort(prefixTimes.begin(), prefixTimes.end());
        prefixTimes.erase(unique(prefixTimes.begin(), prefixTimes.end()), prefixTimes.end());
    }
    size_t prefixPos = 0;
    vector<unsigned char> state(total, 0);
    vector<int> remaining(total), taskFirst(p.n, INT_MAX);
    vector<ll> remainingWork(p.n), mem(p.k, 0), assignedWork(p.k, 0);
    vector<int> running(p.k, 0), ready;
    priority_queue<pair<ll, int>, vector<pair<ll, int>>, greater<pair<ll, int>>> finishes;
    priority_queue<Release, vector<Release>, greater<Release>> releases;
    for (int ti = 0; ti < p.n; ++ti) remainingWork[ti] = p.tasks[ti].sumDur;
    for (int i = 0; i < total; ++i) {
        remaining[i] = (int)p.nodes[i].pred.size();
        if (remaining[i] == 0) {
            state[i] = 1;
            ready.push_back(i);
        }
    }

    auto better = [&](int a, int b) {
        const Node &na = p.nodes[a], &nb = p.nodes[b];
        const Task &ta = p.tasks[na.task], &tb = p.tasks[nb.task];
        if (cfg.freshFirst) {
            bool ua = taskFirst[na.task] == INT_MAX;
            bool ub = taskFirst[nb.task] == INT_MAX;
            if (ua != ub) return ua;
        }
        ld ka = 0, kb = 0;
        switch (cfg.priority) {
            case 0: ka = -(ld)na.crit * 1000000 - na.dur * 1000; break;
            case 1: ka = -(ld)na.dur * 1000000 - na.crit * 1000; break;
            case 2: ka = remainingWork[na.task] * 1000000 - (ld)na.crit * 1000; break;
            case 3: ka = -(ld)ta.crit * 1000000 - (ld)na.crit * 1000; break;
            case 4: ka = -remainingWork[na.task] * 1000000 + na.task * 1000; break;
            case 5: ka = (ld)na.task * 1000000 + na.local; break;
            case 6: ka = -(ld)na.succ.size() * 1000000 - (ld)na.crit * 1000; break;
            case 8: ka = (cfg.startHint ? (ld)(*cfg.startHint)[a] * 1000000LL : (ld)na.crit * 1000000LL) + (ld)na.crit * 1000LL + na.local; break;
            default: ka = (ld)(mix64(cfg.seed ^ (uint64_t)(a + 1)) >> 1); break;
        }
        switch (cfg.priority) {
            case 0: kb = -(ld)nb.crit * 1000000 - nb.dur * 1000; break;
            case 1: kb = -(ld)nb.dur * 1000000 - nb.crit * 1000; break;
            case 2: kb = remainingWork[nb.task] * 1000000 - (ld)nb.crit * 1000; break;
            case 3: kb = -(ld)tb.crit * 1000000 - (ld)nb.crit * 1000; break;
            case 4: kb = -remainingWork[nb.task] * 1000000 + nb.task * 1000; break;
            case 5: kb = (ld)nb.task * 1000000 + nb.local; break;
            case 6: kb = -(ld)nb.succ.size() * 1000000 - (ld)nb.crit * 1000; break;
            case 8: kb = (cfg.startHint ? (ld)(*cfg.startHint)[b] * 1000000LL : (ld)nb.crit * 1000000LL) + (ld)nb.crit * 1000LL + nb.local; break;
            default: kb = (ld)(mix64(cfg.seed ^ (uint64_t)(b + 1)) >> 1); break;
        }
        if (cfg.jitter != 0.0 && cfg.priority != 7) {
            ld scale = max(1.0L, max(fabsl(ka), fabsl(kb)));
            ka += randomSigned(cfg.seed, a) * (ld)cfg.jitter * scale;
            kb += randomSigned(cfg.seed, b) * (ld)cfg.jitter * scale;
        }
        if (ka != kb) return ka < kb;
        if (na.task != nb.task) return na.task < nb.task;
        return na.local < nb.local;
    };

    auto chooseGPU = [&](int i) {
        const Node &node = p.nodes[i];
        int bestGpu = -1;
        ld bestScore = 1e100L;
        for (int g = 0; g < p.k; ++g) {
            if (running[g] >= p.b) continue;
            ll cross = 0;
            int sameCount = 0;
            for (int ei : node.inEdges) {
                const Edge &e = p.edges[ei];
                if (s.gpu[e.u] == g) {
                    ++sameCount;
                } else {
                    cross += e.size;
                }
            }
            ll add = node.outSum + cross;
            if (mem[g] + add > p.cap[g]) continue;
            ld work = assignedWork[g];
            ld ratio = (ld)(mem[g] + add) / max(1LL, p.cap[g]);
            ld score = 0;
            switch (cfg.gpuMode) {
                case 0: score = cross * 1e12L + work * 1e5L + running[g] * 1e6L + ratio * 1e3L; break;
                case 1: score = work * 1e6L + running[g] * 1e4L + cross * 100 + ratio * 1e3L; break;
                case 2: score = cross * 1e5L + work * 100 + running[g] * 10 + ratio * 1e3L; break;
                case 3: score = ratio * 1e12L + cross * 1e5L + work; break;
                case 4: score = (cross ? 1e15L : 0) + cross * 1e8L + work * 1e3L + running[g]; break;
                case 5: score = work * 1e6L + cross * 10 + ratio * 1e3L; break;
                case 6: score = -(ld)(mem[g] + add) * 1e6L + cross * 10 + work; break;
                case 7: score = -(ld)p.cap[g] * 1e6L + cross * 100 + work; break;
                case 8: score = running[g] * 1e12L + work * 1e6L + cross * 100; break;
                case 9:
                    if (cfg.hint && (*cfg.hint)[i] == g) score -= 1e18L;
                    score += cross * 1e5L + work * 100 + running[g] * 10 + ratio * 1e3L;
                    break;
                default: score = sameCount * 1e12L - cross * 1e6L + work * 1e3L; break;
            }
            if (cfg.gpuJitter != 0.0) {
                ld scale = max(1.0L, fabsl(score));
                score += randomSigned(cfg.seed ^ 0x94d049bb133111ebULL, g) *
                         (ld)cfg.gpuJitter * scale;
            }
            if (score < bestScore) {
                bestScore = score;
                bestGpu = g;
            }
        }
        return bestGpu;
    };

    ll now = 1;
    int scheduled = 0;
    auto launchNode = [&](int i, int g) {
        if (state[i] != 1 || g < 0 || g >= p.k || running[g] >= p.b) return false;
        const Node &node = p.nodes[i];
        ll crossSum = 0;
        for (int ei : node.inEdges) {
            const Edge &e = p.edges[ei];
            if (s.gpu[e.u] < 0) return false;
            if (s.gpu[e.u] != g) crossSum += e.size;
        }
        ll add = node.outSum + crossSum;
        if (mem[g] + add > p.cap[g]) return false;
        s.start[i] = (int)now;
        s.gpu[i] = g;
        state[i] = 2;
        ++running[g];
        ++scheduled;
        assignedWork[g] += node.dur;
        remainingWork[node.task] -= node.dur;
        taskFirst[node.task] = min(taskFirst[node.task], (int)now);
        mem[g] += add;
        ll finish = now + node.dur;
        finishes.push({finish, i});
        for (int ei : node.inEdges) {
            const Edge &e = p.edges[ei];
            int pg = s.gpu[e.u];
            if (pg == g) {
                releases.push({finish - 1, g, e.size});
            } else {
                releases.push({now, pg, e.size});
                releases.push({finish - 1, g, e.size});
            }
        }
        return true;
    };

    auto launchReadyFree = [&](bool onlyDestroyed) {
        sort(ready.begin(), ready.end(), better);
        vector<int> deferred;
        for (int i : ready) {
            if (state[i] != 1) continue;
            if (onlyDestroyed && (!freeTasks || !(*freeTasks)[p.nodes[i].task])) {
                deferred.push_back(i);
                continue;
            }
            int g = chooseGPU(i);
            if (g < 0 || !launchNode(i, g)) {
                deferred.push_back(i);
                continue;
            }
        }
        ready.swap(deferred);
    };

    while (scheduled < total) {
        if (chrono::steady_clock::now() >= deadline) return result;
        while (!finishes.empty() && finishes.top().first <= now) {
            auto [finish, i] = finishes.top();
            finishes.pop();
            if (finish != now) return result;
            state[i] = 3;
            --running[s.gpu[i]];
            for (int w : p.nodes[i].succ) {
                if (state[w] == 0 && --remaining[w] == 0) {
                    state[w] = 1;
                    ready.push_back(w);
                }
            }
        }
        ready.erase(remove_if(ready.begin(), ready.end(), [&](int i) { return state[i] != 1; }), ready.end());
        if (prefix && now <= prefixEnd) {
            if (prefixPos < prefixTimes.size() && prefixTimes[prefixPos] < now) return result;
            if (prefixPos < prefixTimes.size() && prefixTimes[prefixPos] == now) {
                ++prefixPos;
                vector<int> forced;
                for (int i = 0; i < total; ++i) {
                    bool destroyed = freeTasks && (*freeTasks)[p.nodes[i].task];
                    if (!destroyed && prefix->start[i] == now) forced.push_back(i);
                }
                sort(forced.begin(), forced.end(), [&](int a, int b) {
                    if (p.nodes[a].task != p.nodes[b].task) return p.nodes[a].task < p.nodes[b].task;
                    return p.nodes[a].local < p.nodes[b].local;
                });
                for (int i : forced) {
                    if (!launchNode(i, prefix->gpu[i])) return result;
                }
                ready.erase(remove_if(ready.begin(), ready.end(), [&](int i) { return state[i] != 1; }), ready.end());
            }
            if (freeTasks) launchReadyFree(true);
        } else {
            launchReadyFree(false);
        }
        while (!releases.empty() && releases.top().time <= now) {
            Release r = releases.top();
            releases.pop();
            if (r.time != now) return result;
            mem[r.gpu] -= r.amount;
            if (mem[r.gpu] < 0) return result;
        }
        if (scheduled == total) break;
        ll next = LLONG_MAX;
        if (!finishes.empty()) next = min(next, finishes.top().first);
        if (!releases.empty()) next = min(next, releases.top().time);
        if (prefix && now < prefixEnd && prefixPos < prefixTimes.size() && prefixTimes[prefixPos] <= prefixEnd) {
            next = min(next, (ll)prefixTimes[prefixPos]);
        }
        if (next == LLONG_MAX || next <= now) return result;
        now = next;
    }
    evaluate(p, s);
    result.ok = true;
    return result;
}

static bool conservativeSchedule(const Problem &p, Schedule &best) {
    vector<int> order(p.n);
    iota(order.begin(), order.end(), 0);
    bool found = false;
    for (int orderMode = 0; orderMode < 7; ++orderMode) {
        sort(order.begin(), order.end(), [&](int a, int b) {
            const Task &x = p.tasks[a], &y = p.tasks[b];
            switch (orderMode) {
                case 0: return x.totalTensor != y.totalTensor ? x.totalTensor < y.totalTensor : x.id < y.id;
                case 1: return x.sumDur != y.sumDur ? x.sumDur < y.sumDur : x.id < y.id;
                case 2: return x.totalTensor != y.totalTensor ? x.totalTensor > y.totalTensor : x.id < y.id;
                case 3: return x.sumDur != y.sumDur ? x.sumDur > y.sumDur : x.id < y.id;
                case 4: return x.sinkSum != y.sinkSum ? x.sinkSum < y.sinkSum : x.id < y.id;
                case 5: return x.sinkSum != y.sinkSum ? x.sinkSum > y.sinkSum : x.id < y.id;
                default: return x.crit != y.crit ? x.crit > y.crit : x.id < y.id;
            }
        });
        for (int packMode = 0; packMode < 4; ++packMode) {
            vector<int> assign(p.n, -1);
            vector<ll> permanent(p.k, 0);
            bool possible = true;
            for (int ti : order) {
                const Task &t = p.tasks[ti];
                int chosen = -1;
                ll chosenKey = LLONG_MAX;
                for (int g = 0; g < p.k; ++g) {
                    if (permanent[g] + t.totalTensor > p.cap[g]) continue;
                    ll key = 0;
                    if (packMode == 0) key = p.cap[g];
                    else if (packMode == 1) key = permanent[g];
                    else if (packMode == 2) key = -(p.cap[g] - permanent[g] - t.totalTensor);
                    else key = (ll)((ld)permanent[g] * 1000000 / max(1LL, p.cap[g]));
                    if (key < chosenKey) {
                        chosenKey = key;
                        chosen = g;
                    }
                }
                if (chosen < 0) {
                    possible = false;
                    break;
                }
                assign[ti] = chosen;
                permanent[chosen] += t.sinkSum;
            }
            if (!possible) continue;
            Schedule cand;
            cand.start.assign(p.nodes.size(), -1);
            cand.gpu.assign(p.nodes.size(), -1);
            ll now = 0;
            for (int ti : order) {
                const Task &t = p.tasks[ti];
                for (int i = t.begin; i < t.end; ++i) {
                    cand.start[i] = (int)now;
                    cand.gpu[i] = assign[ti];
                    now += p.nodes[i].dur;
                }
            }
            if (validateSchedule(p, cand) && (!found || cand.value < best.value)) {
                best = move(cand);
                found = true;
            }
        }
    }
    return found;
}

static bool baselineLikeSchedule(const Problem &p, Schedule &best) {
    int total = (int)p.nodes.size();
    Schedule cand;
    cand.start.assign(total, -1);
    cand.gpu.assign(total, -1);
    vector<int> remaining(total), assigned(p.n, -1), waiting(p.n);
    vector<unsigned char> state(total, 0);
    vector<ll> reserved(p.k, 0);
    vector<int> running(p.k, 0);
    vector<deque<int>> queues(p.k);
    priority_queue<tuple<ll, int, int, int>, vector<tuple<ll, int, int, int>>,
                   greater<tuple<ll, int, int, int>>> events;
    iota(waiting.begin(), waiting.end(), 0);
    for (int i = 0; i < total; ++i) remaining[i] = (int)p.nodes[i].pred.size();
    int scheduled = 0;
    ll decision = 0;

    auto admit = [&]() {
        sort(waiting.begin(), waiting.end(), [&](int a, int b) {
            if (p.tasks[a].totalTensor != p.tasks[b].totalTensor)
                return p.tasks[a].totalTensor < p.tasks[b].totalTensor;
            return p.tasks[a].id < p.tasks[b].id;
        });
        vector<int> still;
        for (int ti : waiting) {
            int chosen = -1;
            for (int g = p.k - 1; g >= 0; --g) {
                if (p.cap[g] - reserved[g] >= p.tasks[ti].totalTensor) {
                    chosen = g;
                    break;
                }
            }
            if (chosen < 0) {
                still.push_back(ti);
                continue;
            }
            assigned[ti] = chosen;
            reserved[chosen] += p.tasks[ti].totalTensor;
            const Task &t = p.tasks[ti];
            for (int i = t.begin; i < t.end; ++i) {
                if (remaining[i] == 0) {
                    state[i] = 1;
                    queues[chosen].push_back(i);
                }
            }
        }
        waiting.swap(still);
    };

    while (scheduled < total) {
        admit();
        ll start = decision + 1;
        while (!events.empty() && get<0>(events.top()) <= start) {
            auto [finish, g, ti, local] = events.top();
            events.pop();
            if (finish != start) return false;
            int i = p.tasks[ti].begin + local;
            state[i] = 3;
            --running[g];
            ll inputSum = 0;
            for (int ei : p.nodes[i].inEdges) inputSum += p.edges[ei].size;
            reserved[g] -= inputSum;
            for (int w : p.nodes[i].succ) {
                if (state[w] == 0 && --remaining[w] == 0) {
                    state[w] = 1;
                    queues[g].push_back(w);
                }
            }
        }
        for (int g = 0; g < p.k; ++g) {
            while (!queues[g].empty() && running[g] < p.b) {
                int i = queues[g].front();
                queues[g].pop_front();
                if (state[i] != 1) continue;
                const Node &node = p.nodes[i];
                state[i] = 2;
                ++running[g];
                ++scheduled;
                cand.start[i] = (int)start;
                cand.gpu[i] = g;
                events.push({start + node.dur, g, node.task, node.local});
            }
        }
        if (scheduled == total) break;
        bool fits = false;
        for (int ti : waiting) {
            for (int g = 0; g < p.k; ++g) {
                if (p.cap[g] - reserved[g] >= p.tasks[ti].totalTensor) {
                    fits = true;
                    break;
                }
            }
            if (fits) break;
        }
        ll nextDecision;
        if (fits) nextDecision = decision + 1;
        else if (!events.empty()) nextDecision = get<0>(events.top()) - 1;
        else return false;
        if (nextDecision <= decision) return false;
        decision = nextDecision;
    }
    if (!validateSchedule(p, cand)) return false;
    if (cand.value < best.value) {
        best = move(cand);
        return true;
    }
    return false;
}


static bool serialSchedule(const Problem &p, Schedule &best) {
    Schedule cand;
    int total = (int)p.nodes.size();
    cand.start.assign(total, -1);
    cand.gpu.assign(total, -1);
    int now = 1;
    for (const Task &t : p.tasks) {
        for (int i = t.begin; i < t.end; ++i) {
            cand.start[i] = now;
            cand.gpu[i] = 0;
            now += p.nodes[i].dur;
        }
    }
    evaluate(p, cand);
    best = move(cand);
    return true;
}

static int envInt(const char *name, int fallback) {
    const char *s = getenv(name);
    if (!s || !*s) return fallback;
    try { return stoi(s); } catch (...) { return fallback; }
}

static double envDouble(const char *name, double fallback) {
    const char *s = getenv(name);
    if (!s || !*s) return fallback;
    try { return stod(s); } catch (...) { return fallback; }
}

static int e27HorizonMode = 0;
static int e27HorizonPercentStep = 5;
static int e27HorizonMax = 0;
static int e27HorizonPick = 0;
static int e27PriorityMode = 0;
static int e27GpuMode = 0;
static int e27FreshMode = 0;
static int e27JitterMode = 0;
static double e27GpuJitter = 0.0;
static int e27ParentMode = 0;
static int e27BeamDiversity = 0;
static int e27EqualPerValue = 2;
static int e27GpuSignatureCap = 0;
static int e27DestroyEvery = 0;
static int e27DestroyCount = 1;
static int e27DestroyMode = 1;

static ll scheduleLowerBound(const Problem &p) {
    ll sum = 0, mx = 0;
    for (const Task &t : p.tasks) {
        sum += t.crit;
        mx = max(mx, (ll)t.crit);
    }
    return sum + mx + 1;
}

static vector<int> horizonCandidates(const Schedule &s) {
    vector<int> times;
    if (e27HorizonMode != 2) {
        for (int x : s.start) {
            if (x > 1 && x < s.makespan) times.push_back(x);
            if (e27HorizonMode == 4 && x - 1 > 1 && x - 1 < s.makespan) times.push_back(x - 1);
        }
    }
    int step = max(1, e27HorizonPercentStep);
    for (int pct = step; pct < 100; pct += step) {
        int x = (int)((ll)s.makespan * pct / 100);
        if (x > 1 && x < s.makespan) times.push_back(x);
    }
    sort(times.begin(), times.end());
    times.erase(unique(times.begin(), times.end()), times.end());
    if (e27HorizonMode == 3 && e27HorizonMax > 0 && (int)times.size() > e27HorizonMax) {
        vector<int> thin;
        int n = (int)times.size(), cap = e27HorizonMax;
        thin.reserve(cap);
        for (int i = 0; i < cap; ++i) {
            int at = cap == 1 ? n / 2 : (int)((ll)i * (n - 1) / (cap - 1));
            thin.push_back(times[at]);
        }
        times.swap(thin);
    }
    return times;
}

static uint64_t scheduleGpuSignature(const Schedule &s) {
    uint64_t h = 0x123456789abcdef0ULL;
    for (int g : s.gpu) h = mix64(h ^ (uint64_t)(g + 1));
    return h;
}

static void addToBeam(vector<Schedule> &beam, const Schedule &cand, size_t width) {
    if (e27BeamDiversity == 0) {
        if (beam.size() >= width && cand.value >= beam.back().value) return;
        for (const Schedule &s : beam) if (s.value == cand.value) return;
    } else {
        if (beam.size() >= width && cand.value > beam.back().value) return;
        int equalValues = 0, sameGpu = 0;
        uint64_t signature = scheduleGpuSignature(cand);
        for (const Schedule &s : beam) {
            if (s.value != cand.value) continue;
            ++equalValues;
            if (s.start == cand.start && s.gpu == cand.gpu) return;
            if (e27GpuSignatureCap > 0 && scheduleGpuSignature(s) == signature) ++sameGpu;
        }
        if (equalValues >= e27EqualPerValue) return;
        if (e27GpuSignatureCap > 0 && sameGpu >= e27GpuSignatureCap) return;
    }
    beam.push_back(cand);
    sort(beam.begin(), beam.end(), [](const Schedule &a, const Schedule &b) {
        return a.value < b.value;
    });
    if (beam.size() > width) beam.resize(width);
}

static int offlineBudgetMs = 650;
static int offlineAttemptOverride = -1;

int offline_main(int N, int K_, int B_) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    auto started = chrono::steady_clock::now();
    Problem p = readProblem(N, K_, B_);
    int total = (int)p.nodes.size();
    if (total == 0) {
        cout << 0 << '\n';
        return 0;
    }
    int budgetMs = min(800, max(1, envInt("E27_BUDGET_MS", offlineBudgetMs < 400 ? offlineBudgetMs : 675)));
    auto deadline = started + chrono::milliseconds(budgetMs);
    const ll lowerBound = scheduleLowerBound(p);
    Schedule best;
    bool haveBest = total > 2000 ? serialSchedule(p, best) : conservativeSchedule(p, best);
    if (chrono::steady_clock::now() < deadline) {
        if (baselineLikeSchedule(p, best)) haveBest = true;
    }

    int defaultAttempts;
    if (total <= 100) defaultAttempts = 320;
    else if (total <= 400) defaultAttempts = 220;
    else if (total <= 1500) defaultAttempts = 48;
    else if (total <= 6000) defaultAttempts = 20;
    else if (total <= 20000) defaultAttempts = p.k >= 8 ? 8 : (p.k >= 4 ? 1 : 0);
    else defaultAttempts = p.k >= 8 ? 1 : 0;
    int attempts = max(0, envInt("OFFLINE_AGENT_ATTEMPTS", defaultAttempts));
    if (offlineAttemptOverride >= 0) attempts = offlineAttemptOverride;

    size_t beamWidth = 16;
    vector<Schedule> beam;
    auto consider = [&](Simulation &&cand, bool keepInBeam) {
        if (!cand.ok) return;
        if (!keepInBeam && cand.schedule.value >= best.value) return;
        if (keepInBeam && beam.size() >= beamWidth &&
            (e27BeamDiversity == 0 ? cand.schedule.value >= beam.back().value
                                   : cand.schedule.value > beam.back().value)) return;
        if (!validateSchedule(p, cand.schedule)) return;
        if (cand.schedule.value < best.value) {
            best = cand.schedule;
            haveBest = true;
        }
        if (keepInBeam) addToBeam(beam, cand.schedule, beamWidth);
    };

    int fixed = min(attempts, 72);
    for (int a = 0; a < fixed && chrono::steady_clock::now() < deadline; ++a) {
        Config cfg;
        cfg.priority = a % 8;
        cfg.gpuMode = (a / 8) % 9;
        cfg.freshFirst = ((a / 8) + a) % 2 == 0;
        cfg.seed = 0x123456789abcdef0ULL + (uint64_t)a;
        consider(simulate(p, cfg, deadline), false);
    }
    for (int a = fixed; a < attempts && chrono::steady_clock::now() < deadline; ++a) {
        Config cfg;
        cfg.priority = a % 8;
        cfg.gpuMode = (a * 7) % 11;
        cfg.freshFirst = a % 3 == 0;
        cfg.jitter = 0.03 + (double)(mix64((uint64_t)a) % 40) / 100.0;
        cfg.seed = mix64(0x9e3779b97f4a7c15ULL * (uint64_t)(a + 1));
        if (haveBest && a % 2 == 0) cfg.hint = &best.gpu;
        consider(simulate(p, cfg, deadline), false);
    }

    if (haveBest) addToBeam(beam, best, beamWidth);
    int rollingAttempts = total <= 6000 ? max(0, envInt("ADV_BEAM_ROLLING_ITERS", 10000)) : (total <= 20000 && p.k >= 8 ? 500 : 0);
    for (int it = 0; it < rollingAttempts && haveBest && best.value > lowerBound &&
         chrono::steady_clock::now() < deadline; ++it) {
        if (beam.empty()) break;
        size_t bi = (it % 5 == 0) ? 0 : (size_t)(it * 7) % beam.size();
        const Schedule &parent = beam[bi];
        vector<int> horizons = horizonCandidates(parent);
        Config cfg;
        cfg.priority = it % 10;
        cfg.gpuMode = (it * 7 + (int)bi) % 11;
        cfg.freshFirst = ((it / 3) + (int)bi) % 2 == 0;
        cfg.jitter = cfg.priority == 8 ? 0.0 : 0.02 + (double)(mix64((uint64_t)it) % 30) / 100.0;
        cfg.seed = mix64(0x6a09e667f3bcc909ULL * (uint64_t)(it + 1));
        cfg.hint = &parent.gpu;
        cfg.startHint = &parent.start;
        if (horizons.empty() || it % 11 == 10) {
            consider(simulate(p, cfg, deadline), true);
        } else {
            int horizon = horizons[(size_t)(it * 13 + bi * 5) % horizons.size()];
            consider(simulate(p, cfg, deadline, &parent, horizon), true);
        }
    }

    // E27 keeps the original neighborhood as a full first phase, then spends a
    // bounded extra budget on a more diverse rolling-horizon neighborhood.
    int extraMs = max(0, envInt("E27_EXTRA_MS", total <= 20000 ? 175 : 0));
    int finalBudgetMs = min(850, budgetMs + extraMs);
    if (total > 4000) finalBudgetMs = min(finalBudgetMs, 800);
    auto extraDeadline = started + chrono::milliseconds(finalBudgetMs);
    if (extraMs > 0 && haveBest && best.value > lowerBound &&
        chrono::steady_clock::now() < extraDeadline) {
        e27HorizonMode = max(0, min(4, envInt("E27_HORIZON_MODE", 4)));
        e27HorizonPercentStep = max(1, envInt("E27_HORIZON_PERCENT_STEP", 5));
        e27HorizonMax = max(0, envInt("E27_HORIZON_MAX", 0));
        e27HorizonPick = max(0, min(3, envInt("E27_HORIZON_PICK", 0)));
        e27PriorityMode = max(0, min(4, envInt("E27_PRIORITY_MODE", 4)));
        e27GpuMode = max(0, min(3, envInt("E27_GPU_MODE", 2)));
        e27FreshMode = max(0, min(3, envInt("E27_FRESH_MODE", 0)));
        e27JitterMode = max(0, min(4, envInt("E27_JITTER_MODE", 2)));
        e27GpuJitter = max(0.0, envDouble("E27_GPU_JITTER", 0.005));
        e27ParentMode = max(0, min(4, envInt("E27_PARENT_MODE", 2)));
        e27BeamDiversity = max(0, min(1, envInt("E27_BEAM_DIVERSITY", 1)));
        e27EqualPerValue = max(1, envInt("E27_EQUAL_PER_VALUE", 3));
        e27GpuSignatureCap = max(0, envInt("E27_GPU_SIGNATURE_CAP", 0));
        e27DestroyEvery = max(0, envInt("E27_DESTROY_EVERY", 0));
        e27DestroyCount = max(1, envInt("E27_DESTROY_COUNT", 1));
        e27DestroyMode = max(1, min(6, envInt("E27_DESTROY_MODE", 1)));
        beamWidth = (size_t)max(1, envInt("E27_BEAM_WIDTH", 24));
        if (beam.size() > beamWidth) beam.resize(beamWidth);
        int extraAttempts = total <= 6000 ? max(0, envInt("E27_EXTRA_ITERS", 10000)) :
                           (total <= 20000 && p.k >= 8 ? max(0, envInt("E27_EXTRA_ITERS", 500)) : 0);
        vector<unsigned char> freeTasks(p.n, 0);
        vector<int> destroyOrder(p.n);
        iota(destroyOrder.begin(), destroyOrder.end(), 0);
        for (int it = 0; it < extraAttempts && haveBest && best.value > lowerBound &&
             chrono::steady_clock::now() < extraDeadline; ++it) {
            if (beam.empty()) break;
            size_t bi = 0;
            switch (e27ParentMode) {
                case 1: bi = (size_t)it % beam.size(); break;
                case 2: bi = it % 3 == 0 ? 0 : (size_t)(it * 7) % beam.size(); break;
                case 3: bi = (size_t)(mix64((uint64_t)it + 0x123456789ULL) % beam.size()); break;
                case 4: {
                    size_t pos = (size_t)it % beam.size();
                    bi = ((it / (int)beam.size()) & 1) ? beam.size() - 1 - pos : pos;
                    break;
                }
                default: bi = (it % 5 == 0) ? 0 : (size_t)(it * 7) % beam.size(); break;
            }
            const Schedule &parent = beam[bi];
            vector<int> horizons = horizonCandidates(parent);
            Config cfg;
            switch (e27PriorityMode) {
                case 1: {
                    static constexpr int seq[] = {0, 1, 2, 3, 4, 5, 6, 8, 7, 9};
                    cfg.priority = seq[(size_t)(it + bi) % 10];
                    break;
                }
                case 2: cfg.priority = it % 4 == 3 ? 7 : (int)((it * 3 + bi) % 9); break;
                case 3: cfg.priority = it % 3 == 0 ? 2 : (it % 3 == 1 ? 0 : 3); break;
                case 4: cfg.priority = it % 2 ? 8 : (int)((it * 5 + bi) % 8); break;
                default: cfg.priority = it % 10; break;
            }
            switch (e27GpuMode) {
                case 1: cfg.gpuMode = (it * 5 + (int)bi * 3) % 11; break;
                case 2: cfg.gpuMode = (it + (int)bi) % 11; break;
                case 3: cfg.gpuMode = it % 9; break;
                default: cfg.gpuMode = (it * 7 + (int)bi) % 11; break;
            }
            switch (e27FreshMode) {
                case 1: cfg.freshFirst = false; break;
                case 2: cfg.freshFirst = it % 2 == 0; break;
                case 3: cfg.freshFirst = it % 3 == 0; break;
                default: cfg.freshFirst = ((it / 3) + (int)bi) % 2 == 0; break;
            }
            switch (e27JitterMode) {
                case 1: cfg.jitter = 0.005 + (double)(mix64((uint64_t)it) % 16) / 1000.0; break;
                case 2: cfg.jitter = 0.01 + (double)(mix64((uint64_t)it) % 21) / 100.0; break;
                case 3: cfg.jitter = 0.03 + (double)(mix64((uint64_t)it) % 31) / 100.0; break;
                case 4: cfg.jitter = 0.0; break;
                default: cfg.jitter = cfg.priority == 8 ? 0.0 :
                    0.02 + (double)(mix64((uint64_t)it) % 30) / 100.0; break;
            }
            cfg.gpuJitter = e27GpuJitter;
            cfg.seed = mix64(0x6a09e667f3bcc909ULL * (uint64_t)(it + 1));
            cfg.hint = &parent.gpu;
            cfg.startHint = &parent.start;
            bool wholeDestroy = e27DestroyMode >= 4;
            bool doDestroy = e27DestroyEvery > 0 && (it + 1) % e27DestroyEvery == 0 &&
                             p.n > 1 && (wholeDestroy || !horizons.empty());
            int horizon = 0;
            if (!horizons.empty()) {
                size_t hi = 0;
                switch (e27HorizonPick) {
                    case 1: hi = (size_t)it % horizons.size(); break;
                    case 2: hi = (size_t)(mix64((uint64_t)it + 0xabcdefULL) % horizons.size()); break;
                    case 3: hi = (size_t)bi % horizons.size(); break;
                    default: hi = (size_t)(it * 13 + bi * 5) % horizons.size(); break;
                }
                horizon = horizons[hi];
            }
            if (doDestroy) {
                fill(freeTasks.begin(), freeTasks.end(), 0);
                sort(destroyOrder.begin(), destroyOrder.end(), [&](int a, int b) {
                    if (e27DestroyMode == 1 || e27DestroyMode == 4) {
                        uint64_t ka = mix64(cfg.seed ^ (0xd1b54a32d192ed03ULL * (uint64_t)(a + 1)));
                        uint64_t kb = mix64(cfg.seed ^ (0xd1b54a32d192ed03ULL * (uint64_t)(b + 1)));
                        return ka != kb ? ka < kb : a < b;
                    }
                    if (e27DestroyMode == 2 || e27DestroyMode == 5) {
                        return p.tasks[a].sumDur != p.tasks[b].sumDur ?
                               p.tasks[a].sumDur > p.tasks[b].sumDur : a < b;
                    }
                    return p.tasks[a].totalTensor != p.tasks[b].totalTensor ?
                           p.tasks[a].totalTensor > p.tasks[b].totalTensor : a < b;
                });
                int count = min(p.n, e27DestroyCount);
                for (int i = 0; i < count; ++i) freeTasks[destroyOrder[i]] = 1;
                int prefixEnd = wholeDestroy ? parent.makespan : horizon;
                consider(simulate(p, cfg, extraDeadline, &parent, prefixEnd, &freeTasks), true);
            } else if (horizons.empty() || it % 11 == 10) {
                consider(simulate(p, cfg, extraDeadline), true);
            } else {
                consider(simulate(p, cfg, extraDeadline, &parent, horizon), true);
            }
        }
    }

    if (!haveBest) {
        best.start.assign(total, 1);
        best.gpu.assign(total, 0);
        int now = 1;
        for (int ti = 0; ti < p.n; ++ti) {
            const Task &t = p.tasks[ti];
            for (int i = t.begin; i < t.end; ++i) {
                best.start[i] = now;
                best.gpu[i] = 0;
                now += p.nodes[i].dur;
            }
        }
    }
    cout << total << '\n';
    for (int i = 0; i < total; ++i) {
        const Node &node = p.nodes[i];
        cout << p.tasks[node.task].id << ' ' << node.local + 1 << ' '
             << best.start[i] << ' ' << best.gpu[i] + 1 << '\n';
    }
    cout.flush();
    return 0;
}
}

// E28 uses only the initial online arrival batch. No later task, arrival, or
// schedule outcome is visible to the selector.
enum E28Feature {
    E28_LOG_N, E28_K, E28_LOG_B, E28_LOG_MAX_CAP, E28_LOG_MIN_CAP,
    E28_LOG_CAP_RATIO, E28_CAP_CV, E28_LOG_SUM_CAP, E28_LOG_BATCH_COUNT,
    E28_LOG_BATCH_NODES, E28_LOG_BATCH_EDGES, E28_LOG_BATCH_DUR,
    E28_LOG_BATCH_TENSOR, E28_AVG_NODES, E28_MAX_NODES, E28_AVG_EDGES,
    E28_MAX_EDGES, E28_AVG_DUR, E28_MAX_DUR, E28_AVG_TENSOR,
    E28_MAX_TENSOR, E28_AVG_CRIT, E28_MAX_CRIT, E28_AVG_EST_REMAIN,
    E28_MAX_EST_REMAIN, E28_AVG_ROOTS, E28_MAX_ROOTS, E28_AVG_SINKS,
    E28_MAX_SINKS, E28_AVG_PARALLEL, E28_MAX_PARALLEL,
    E28_BATCH_TENSOR_OVER_MAX_CAP, E28_LOG_BATCH_FRACTION,
    E28_AVG_TENSOR_PER_NODE, E28_MAX_TENSOR_PER_NODE, E28_AVG_DENSITY,
    E28_MAX_DENSITY, E28_BATCH_TENSOR_OVER_SUM_CAP,
    E28_MAX_TENSOR_OVER_MAX_CAP, E28_AVG_TENSOR_OVER_MAX_CAP,
    E28_AVG_NODE_DUR, E28_MAX_NODE_DUR, E28_FEATURE_COUNT
};

struct E28Features {
    array<double, E28_FEATURE_COUNT> x{};
};

struct E28TaskInfo {
    int n = 0, m = 0, roots = 0, sinks = 0;
    long long sumDur = 0, totalTensor = 0, criticalPath = 0;
    long long estimatedRemaining = 0, maxDur = 0;
    double parallelism = 0.0, density = 0.0, tensorPerNode = 0.0;
};

static E28TaskInfo e28AnalyzeTask(int n, const vector<int> &dur,
                                  const vector<adaptive::Edge> &edges, int B) {
    E28TaskInfo info;
    info.n = n;
    info.m = (int)edges.size();
    vector<vector<int>> succ(n);
    vector<int> indeg(n, 0), outdeg(n, 0), order;
    order.reserve(n);
    for (int d : dur) {
        info.sumDur += d;
        info.maxDur = max(info.maxDur, (long long)d);
    }
    for (const auto &e : edges) {
        succ[e.u].push_back(e.v);
        ++indeg[e.v];
        ++outdeg[e.u];
        info.totalTensor += e.size;
    }
    queue<int> q;
    for (int v = 0; v < n; ++v) {
        if (indeg[v] == 0) { ++info.roots; q.push(v); }
        if (outdeg[v] == 0) ++info.sinks;
    }
    while (!q.empty()) {
        int v = q.front(); q.pop();
        order.push_back(v);
        for (int w : succ[v]) if (--indeg[w] == 0) q.push(w);
    }
    vector<int> crit(n, 0);
    if ((int)order.size() == n) {
        for (auto it = order.rbegin(); it != order.rend(); ++it) {
            int v = *it;
            crit[v] = dur[v];
            for (int w : succ[v]) crit[v] = max(crit[v], dur[v] + crit[w]);
            info.criticalPath = max(info.criticalPath, (long long)crit[v]);
        }
    } else {
        info.criticalPath = info.sumDur;
    }
    info.estimatedRemaining = max(info.criticalPath,
                                  (info.sumDur + B - 1) / B);
    info.parallelism = (double)info.sumDur / max(1LL, info.criticalPath);
    info.density = (double)info.m / max(1, n - 1);
    info.tensorPerNode = (double)info.totalTensor / max(1, n);
    return info;
}

static E28Features e28MakeFeatures(int N, int K, int B,
                                   const vector<long long> &caps, int incoming,
                                   const vector<E28TaskInfo> &batch) {
    E28Features f;
    long long minCap = *min_element(caps.begin(), caps.end());
    long long maxCap = *max_element(caps.begin(), caps.end());
    long long sumCap = accumulate(caps.begin(), caps.end(), 0LL);
    double meanCap = (double)sumCap / K, variance = 0;
    for (long long c : caps) variance += (c - meanCap) * (c - meanCap);
    long long nodes = 0, edges = 0, dur = 0, tensor = 0;
    double crit = 0, est = 0, roots = 0, sinks = 0, parallel = 0;
    double density = 0, tensorPerNode = 0, nodeDur = 0;
    int maxNodes = 0, maxEdges = 0;
    long long maxDur = 0, maxTensor = 0, maxCrit = 0, maxEst = 0;
    int maxRoots = 0, maxSinks = 0;
    double maxParallel = 0, maxDensity = 0, maxTensorPerNode = 0, maxNodeDur = 0;
    for (const auto &t : batch) {
        nodes += t.n; edges += t.m; dur += t.sumDur; tensor += t.totalTensor;
        crit += t.criticalPath; est += t.estimatedRemaining;
        roots += t.roots; sinks += t.sinks; parallel += t.parallelism;
        density += t.density; tensorPerNode += t.tensorPerNode;
        nodeDur += (double)t.sumDur / max(1, t.n);
        maxNodes = max(maxNodes, t.n); maxEdges = max(maxEdges, t.m);
        maxDur = max(maxDur, t.sumDur); maxTensor = max(maxTensor, t.totalTensor);
        maxCrit = max(maxCrit, t.criticalPath); maxEst = max(maxEst, t.estimatedRemaining);
        maxRoots = max(maxRoots, t.roots); maxSinks = max(maxSinks, t.sinks);
        maxParallel = max(maxParallel, t.parallelism);
        maxDensity = max(maxDensity, t.density);
        maxTensorPerNode = max(maxTensorPerNode, t.tensorPerNode);
        maxNodeDur = max(maxNodeDur, (double)t.sumDur / max(1, t.n));
    }
    double count = max(1, incoming);
    f.x[E28_LOG_N] = log2((double)N + 1);
    f.x[E28_K] = K;
    f.x[E28_LOG_B] = log2((double)B + 1);
    f.x[E28_LOG_MAX_CAP] = log2((double)maxCap + 1);
    f.x[E28_LOG_MIN_CAP] = log2((double)minCap + 1);
    f.x[E28_LOG_CAP_RATIO] = log2((double)maxCap / max(1LL, minCap) + 1);
    f.x[E28_CAP_CV] = sqrt(variance / K) / max(1.0, meanCap);
    f.x[E28_LOG_SUM_CAP] = log2((double)sumCap + 1);
    f.x[E28_LOG_BATCH_COUNT] = log2((double)incoming + 1);
    f.x[E28_LOG_BATCH_NODES] = log2((double)nodes + 1);
    f.x[E28_LOG_BATCH_EDGES] = log2((double)edges + 1);
    f.x[E28_LOG_BATCH_DUR] = log2((double)dur + 1);
    f.x[E28_LOG_BATCH_TENSOR] = log2((double)tensor + 1);
    f.x[E28_AVG_NODES] = nodes / count; f.x[E28_MAX_NODES] = maxNodes;
    f.x[E28_AVG_EDGES] = edges / count; f.x[E28_MAX_EDGES] = maxEdges;
    f.x[E28_AVG_DUR] = (double)dur / count; f.x[E28_MAX_DUR] = maxDur;
    f.x[E28_AVG_TENSOR] = (double)tensor / count; f.x[E28_MAX_TENSOR] = maxTensor;
    f.x[E28_AVG_CRIT] = crit / count; f.x[E28_MAX_CRIT] = maxCrit;
    f.x[E28_AVG_EST_REMAIN] = est / count; f.x[E28_MAX_EST_REMAIN] = maxEst;
    f.x[E28_AVG_ROOTS] = roots / count; f.x[E28_MAX_ROOTS] = maxRoots;
    f.x[E28_AVG_SINKS] = sinks / count; f.x[E28_MAX_SINKS] = maxSinks;
    f.x[E28_AVG_PARALLEL] = parallel / count; f.x[E28_MAX_PARALLEL] = maxParallel;
    f.x[E28_BATCH_TENSOR_OVER_MAX_CAP] = (double)tensor / max(1LL, maxCap);
    f.x[E28_LOG_BATCH_FRACTION] = log2(((double)incoming + 1) / (N + 1));
    f.x[E28_AVG_TENSOR_PER_NODE] = tensorPerNode / count;
    f.x[E28_MAX_TENSOR_PER_NODE] = maxTensorPerNode;
    f.x[E28_AVG_DENSITY] = density / count; f.x[E28_MAX_DENSITY] = maxDensity;
    f.x[E28_BATCH_TENSOR_OVER_SUM_CAP] = (double)tensor / max(1LL, sumCap);
    f.x[E28_MAX_TENSOR_OVER_MAX_CAP] = (double)maxTensor / max(1LL, maxCap);
    f.x[E28_AVG_TENSOR_OVER_MAX_CAP] = (double)tensor / count / max(1LL, maxCap);
    f.x[E28_AVG_NODE_DUR] = nodeDur / count; f.x[E28_MAX_NODE_DUR] = maxNodeDur;
    return f;
}



// Generated by e28_fit_tree.py from legal first-batch features.
// depth=3 min_leaf=10 margin=0.05
struct E28RuleNode {
    int feature; double threshold; int left; int right; int strategy;
};
static constexpr E28RuleNode e28RuleNodes[] = {
    {0, 5.6864325300562939, 1, 2, -1},
    {-1, 0, -1, -1, 0},
    {37, 2.2004734518566282, 3, 6, -1},
    {6, 0.98774394683685507, 4, 5, -1},
    {-1, 0, -1, -1, 1},
    {-1, 0, -1, -1, 2},
    {2, 1.792481250360578, 7, 8, -1},
    {-1, 0, -1, -1, 1},
    {-1, 0, -1, -1, 2},
};

static int e28SelectStrategy(const E28Features &features) {
    int at = 0;
    while (e28RuleNodes[at].feature >= 0) {
        const auto &node = e28RuleNodes[at];
        at = features.x[node.feature] <= node.threshold ? node.left : node.right;
    }
    return e28RuleNodes[at].strategy;
}


int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N, K, B;
    if (!(std::cin >> N >> K >> B)) return 0;

    vector<long long> caps(K);
    for (long long &x : caps) {
        std::cin >> x;
        in.prefix.push_back(to_string(x));
    }

    int t = 0, incoming = 0;
    std::cin >> t >> incoming;
    in.prefix.push_back(to_string(t));
    in.prefix.push_back(to_string(incoming));
    // Empty arrival records are legal online prefix. Replay them unchanged,
    // but base E28 features on the first batch that actually contains tasks.
    while (incoming == 0) {
        if (!(std::cin >> t >> incoming)) return 0;
        in.prefix.push_back(to_string(t));
        in.prefix.push_back(to_string(incoming));
    }

    long long totalNodes = 0;
    long long totalDur = 0;
    vector<E28TaskInfo> firstBatch;
    firstBatch.reserve(incoming);
    for (int j = 0; j < incoming; ++j) {
        int id, n, m;
        std::cin >> id >> n >> m;
        in.prefix.push_back(to_string(id));
        in.prefix.push_back(to_string(n));
        in.prefix.push_back(to_string(m));
        totalNodes += n;
        vector<int> taskDur(n);
        for (int v = 0; v < n; ++v) {
            int d;
            std::cin >> d;
            totalDur += d;
            taskDur[v] = d;
            in.prefix.push_back(to_string(d));
        }
        vector<adaptive::Edge> taskEdges(m);
        for (int e = 0; e < m; ++e) {
            int u, v, s;
            std::cin >> u >> v >> s;
            taskEdges[e] = {u - 1, v - 1, s};
            in.prefix.push_back(to_string(u));
            in.prefix.push_back(to_string(v));
            in.prefix.push_back(to_string(s));
        }
        firstBatch.push_back(e28AnalyzeTask(n, taskDur, taskEdges, B));
    }
    E28Features e28Features = e28MakeFeatures(N, K, B, caps, incoming, firstBatch);
#ifdef E28_EMIT_FEATURES
    cerr << fixed << setprecision(17) << "E28_FEATURES";
    for (double x : e28Features.x) cerr << ' ' << x;
    cerr << '\n';
#endif

    bool allAtOnce = (t == 0 && incoming == N);
    offline::offlineBudgetMs = (totalNodes > 20000 || totalDur > 500000) ? 350 : 650;
    offline::offlineAttemptOverride = totalDur > 500000 ? (K >= 4 ? 2 : 0) : -1;
    if (allAtOnce) {
        return offline::offline_main(N, K, B);
    }

#if E28_FORCE_MODE == 1
    return rolling::rolling_main(N, K, B);
#elif E28_FORCE_MODE == 2
    return adaptive::adaptive_main(N, K, B);
#endif

    // E23: exact/beam task-order and per-DAG concurrency portfolio for small
    // online single-GPU cases.  The rolling plan remains the safe fallback.
    if (N <= 8 && K == 1 && B >= 4)
        return e23::e23Main(N, K, B);

    // E22: joint task-order/GPU/plan beam for small online multi-GPU cases.
    if (N <= 12 && K >= 2 && K <= 6 && B >= 1 && B <= 4)
        return e22::e22Main(N, K, B);

    // The existing small-N rolling planner is the portfolio fallback where
    // lookahead across concurrency limits beats kernel-level online dispatch.
    bool e21SmallRolling = (N <= 16 && B >= 4) || (N <= 20 && B >= 6) ||
                           (N <= 50 && B >= 8);
    if (K == 1 && B >= 1 && B <= 8 && !e21SmallRolling) return e21::e21_main(N, K, B);

    long long minCap = *min_element(caps.begin(), caps.end());
    long long maxCap = *max_element(caps.begin(), caps.end());
    bool e19Adaptive = (double)maxCap / max(1LL, minCap) <= 1.1316652530392988 && B >= 4 && N >= 21;
    if (e19Adaptive) return adaptive::adaptive_main(N, K, B);
    if (K == 1 && (B == 2 || B == 3)) return adaptive::adaptive_main(N, K, B);

#if E28_FORCE_MODE == 3
    // E28 is deliberately downstream of E19/E21/E22/E23 and all existing
    // fallbacks. It may only replace the final rolling/adaptive dispatch.
    if (K > 1 && N >= 13 && N <= 200) {
        int strategy = e28SelectStrategy(e28Features);
        if (strategy == 1) return rolling::rolling_main(N, K, B);
        if (strategy == 2) return adaptive::adaptive_main(N, K, B);
    }
#endif

    if (N <= 50) return rolling::rolling_main(N, K, B);
    if (N <= 100 && B >= 16) return rolling::rolling_main(N, K, B);
    if (N <= 200 && B >= 64) return rolling::rolling_main(N, K, B);
    return adaptive::adaptive_main(N, K, B);
}

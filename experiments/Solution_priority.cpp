#include <bits/stdc++.h>
using namespace std;

#define READY_MODE 2
#define ADMIT_MODE 1
#define SORT_MODE 6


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

#ifndef E08_SRPT
#define E08_SRPT 2.0
#endif
#ifndef E08_CRIT
#define E08_CRIT 6.0
#endif
#ifndef E08_AGE
#define E08_AGE 0.8
#endif
#ifndef E08_FIRST
#define E08_FIRST 1.5
#endif
#ifndef E08_MEM
#define E08_MEM 1.0
#endif
#ifndef E08_SHORT
#define E08_SHORT 1.0
#endif
#ifndef E08_GPU_LOAD
#define E08_GPU_LOAD 1.0
#endif
#ifndef E08_GPU_CRIT
#define E08_GPU_CRIT 0.20
#endif
#ifndef E08_GPU_MEM
#define E08_GPU_MEM 0.20
#endif
#ifndef E08_GPU_RELEASE
#define E08_GPU_RELEASE 0.20
#endif
#ifndef E08_GPU_MODE
#define E08_GPU_MODE 1
#endif
#ifndef E08_FIRST_THRESHOLD
#define E08_FIRST_THRESHOLD 8
#endif
#ifndef E08_AGE_CAP
#define E08_AGE_CAP 64
#endif
#ifndef E08_BASE
#define E08_BASE 10
#endif
#ifndef E08_METRIC_SCALE
#define E08_METRIC_SCALE 10.0
#endif
#ifndef E08_EARLY_RESERVE
#define E08_EARLY_RESERVE 1
#endif
#ifndef E08_LARGE_THRESHOLD
#define E08_LARGE_THRESHOLD 8000
#endif

namespace adaptive {

using ll = long long;

struct Config {
    double srpt, crit, age, first, mem, shortTerm;
    double gpuLoad, gpuCrit, gpuMem, gpuRelease;
    int firstThreshold, ageCap;
};

static constexpr Config CFG{E08_SRPT, E08_CRIT, E08_AGE, E08_FIRST,
                            E08_MEM, E08_SHORT, E08_GPU_LOAD, E08_GPU_CRIT,
                            E08_GPU_MEM, E08_GPU_RELEASE, E08_FIRST_THRESHOLD,
                            E08_AGE_CAP};

struct Edge {
    int u, v, size;
};

struct Task {
    int id = 0, n = 0, m = 0, arrival = 0;
    vector<int> dur;
    vector<Edge> edges;
    vector<vector<int>> pred, succ;
    vector<int> crit, input, output;
    vector<char> state; // 0 waiting, 1 ready, 2 running, 3 done
    ll totalTensor = 0, sumDur = 0, remainingWork = 0;
    ll reserveReleased = 0;
    ll criticalPath = 0;
    int remainingNodes = 0, readyCount = 0, runningCount = 0;
    int firstStart = -1, gpu = -1;
};

struct ReadyItem {
    int tid, v, readyTime;
    Task *task;
};

struct ScoredItem {
    ReadyItem item;
    double score;
    bool operator<(const ScoredItem &other) const {
        if (score != other.score) return score < other.score;
        if (item.tid != other.item.tid) return item.tid > other.item.tid;
        return item.v > other.item.v;
    }
};

struct GPU {
    ll cap = 0, reserved = 0, actualMem = 0, remainingWork = 0, criticalLoad = 0;
    int running = 0;
    double releaseRate = 0.0;
    int lastReleaseTime = 0;
    vector<ReadyItem> ready;
};

struct ReleaseItem {
    int gpu, tid, v;
    ll inputSum, outputSum;
};

static int K, B, currentTime;
static ll totalKernelCount = 0;
static vector<ll> capacities;
static vector<GPU> gpus;
static unordered_map<int, Task> tasks;
static vector<int> waiting;
static priority_queue<tuple<int, int, int, int>,
                    vector<tuple<int, int, int, int>>,
                    greater<tuple<int, int, int, int>>> runningEvents;

static void prepareTask(Task &task) {
    task.pred.assign(task.n, {});
    task.succ.assign(task.n, {});
    task.input.assign(task.n, 0);
    task.output.assign(task.n, 0);
    task.state.assign(task.n, 0);
    task.totalTensor = task.sumDur = task.remainingWork = 0;
    task.reserveReleased = 0;
    task.criticalPath = 0;
    task.remainingNodes = task.n;
    task.readyCount = task.runningCount = 0;
    task.firstStart = -1;
    task.gpu = -1;
    for (int d : task.dur) {
        task.sumDur += d;
        task.remainingWork += d;
    }
    for (const Edge &e : task.edges) {
        task.pred[e.v].push_back(e.u);
        task.succ[e.u].push_back(e.v);
        task.input[e.v] += e.size;
        task.output[e.u] += e.size;
        task.totalTensor += e.size;
    }
    task.crit.assign(task.n, 0);
    for (int v = task.n - 1; v >= 0; --v) {
        int best = 0;
        for (int w : task.succ[v]) best = max(best, task.crit[w]);
        task.crit[v] = task.dur[v] + best;
        task.criticalPath = max(task.criticalPath, (ll)task.crit[v]);
    }
}

static ll freeParallelism() {
    ll running = 0;
    for (const GPU &g : gpus) running += g.running;
    return max(0LL, (ll)K * B - running);
}

static double memoryPressure() {
    ll used = 0, cap = 0;
    for (const GPU &g : gpus) {
        used += g.actualMem;
        cap += g.cap;
    }
    if (cap <= 0) return 0.0L;
    double ratio = (double)used / cap;
    ratio = clamp(ratio, 0.0, 1.0);
    return ratio * ratio;
}

static double inverseNorm(double value, double scale) {
    return 1.0L / (1.0L + value / scale);
}

static double ratioNorm(double value, double scale) {
    return value / (value + scale);
}

static double firstLaunchNorm(const Task &task, int t) {
    if (task.firstStart >= 0) return 0.0L;
    int age = max(0, t - task.arrival);
    int excess = max(0, age - CFG.firstThreshold);
    int capped = min(excess, CFG.ageCap);
    return 0.25L + 0.75L * (double)capped / max(1, CFG.ageCap);
}

static double taskScore(const Task &task, int t, ll freeSlots,
                             double pressure) {
    ll parallelism = max(1LL, min<ll>(task.n, freeSlots));
    double srpt = max((double)task.criticalPath,
                           (double)task.remainingWork / parallelism);
    int age = max(0, t - task.arrival);
    int cappedAge = min(age, CFG.ageCap);
    double releaseRate = (double)task.totalTensor /
                              max(1LL, task.remainingWork);
    double memNorm = pressure * ratioNorm(releaseRate, 0.25L);
    double metrics = CFG.srpt * inverseNorm(srpt, 8.0L)
                        + CFG.crit * ratioNorm((double)task.criticalPath, 8.0L)
                        + CFG.age * (double)cappedAge / max(1, CFG.ageCap)
                        + CFG.first * firstLaunchNorm(task, t)
                        + CFG.mem * memNorm
                        + CFG.shortTerm * inverseNorm((double)task.remainingWork, 32.0L);
#if E08_BASE == 1
    double base = -20.0L * task.arrival + 0.25L * task.criticalPath
                     - 0.01L * task.remainingWork;
#elif E08_BASE == 2
    double base = -(double)task.remainingWork + 0.1L * task.criticalPath
                     - task.arrival;
#elif E08_BASE == 3
    double base = -(double)task.remainingWork;
#elif E08_BASE == 4
    double base = -1000000.0L * task.arrival;
#elif E08_BASE == 5 || E08_BASE == 8 || E08_BASE == 9 || E08_BASE == 10 || E08_BASE == 11
    double base = -20.0L * task.arrival;
#elif E08_BASE == 6
    double base = -(double)task.remainingWork - task.arrival;
#elif E08_BASE == 7
    double base = -20.0L * task.arrival + task.criticalPath;
#else
    double base = 0.0L;
#endif
    return base + E08_METRIC_SCALE * metrics;
}

static double kernelScore(const ReadyItem &item, ll freeSlots,
                               double pressure, double taskPriority) {
    const Task &task = *item.task;
    (void)taskPriority;
    int v = item.v;
    ll width = max(1, task.readyCount + task.runningCount);
    ll parallelism = max(1LL, min(width, freeSlots));
    double srpt = max((double)task.crit[v],
                           (double)task.remainingWork / parallelism);
    int taskAge = max(0, currentTime - task.arrival);
    int readyAge = max(0, currentTime - item.readyTime);
    int age = max(readyAge, taskAge / 2);
    int cappedAge = min(age, CFG.ageCap);
    double releaseRate = (double)task.input[v] /
                              max(1, task.dur[v]);
    double memNorm = pressure * ratioNorm(releaseRate, 2.0L);
    double metrics = CFG.srpt * inverseNorm(srpt, 8.0L)
                        + CFG.crit * ratioNorm((double)task.crit[v], 8.0L)
                        + CFG.age * (double)cappedAge / max(1, CFG.ageCap)
                        + CFG.first * firstLaunchNorm(task, currentTime)
                        + CFG.mem * memNorm
                        + CFG.shortTerm * inverseNorm((double)task.dur[v], 4.0L);
#if E08_BASE == 1 || E08_BASE == 2
    double base = 10.0L * task.crit[v] - task.dur[v];
#elif E08_BASE == 3
    double base = -(double)task.dur[v] + 0.01L * task.crit[v];
#elif E08_BASE == 4
    double base = -1000000.0L * task.crit[v] + 1000.0L * task.dur[v];
#elif E08_BASE == 5
    double base = -10.0L * task.crit[v] + task.dur[v];
#elif E08_BASE == 6
    double base = -(double)task.dur[v] + 0.1L * task.crit[v];
#elif E08_BASE == 7
    double base = 10.0L * task.crit[v] - task.dur[v];
#elif E08_BASE == 8
    double base = 2.0L * task.crit[v] - task.dur[v];
#elif E08_BASE == 9
    double base = task.crit[v] - task.dur[v];
#elif E08_BASE == 10
    double base = totalKernelCount > E08_LARGE_THRESHOLD
                ? -10.0L * task.crit[v] + task.dur[v]
                : 100.0L * taskPriority + 10.0L * task.crit[v] - task.dur[v];
#elif E08_BASE == 11
    double base = totalKernelCount > E08_LARGE_THRESHOLD
                ? -10.0L * task.crit[v] + task.dur[v]
                : 20.0L * taskPriority + task.crit[v] - task.dur[v];
#else
    double base = 0.0L;
#endif
    return base + E08_METRIC_SCALE * metrics;
}

static int chooseGPU(const Task &task) {
    int best = -1;
    double bestScore = numeric_limits<double>::infinity();
    for (int g = 0; g < K; ++g) {
        const GPU &candidate = gpus[g];
        ll effectiveReserved = max(candidate.reserved, candidate.actualMem);
        if (candidate.cap - effectiveReserved < task.totalTensor) continue;
#if E08_GPU_MODE == 1
        ll work = candidate.remainingWork + task.remainingWork;
        ll steps = (work + B - 1) / B;
        double score = (double)steps * 1000000.0L
                          + (double)effectiveReserved * 1000.0L /
                                max(1LL, candidate.cap) - g;
        if (best < 0 || score < bestScore) {
            best = g;
            bestScore = score;
        }
        continue;
#else
        double work = (double)candidate.remainingWork + task.remainingWork;
        double steps = (work + B - 1) / B;
        double loadNorm = ratioNorm(steps, 8.0L);
        double critical = (double)candidate.criticalLoad + task.criticalPath;
        double critNorm = ratioNorm(critical, 8.0L);
        double memNorm = (double)(effectiveReserved + task.totalTensor) /
                              max(1LL, candidate.cap);
        double release = (double)candidate.releaseRate /
                              max(1LL, candidate.cap);
        double releaseNorm = ratioNorm(release, 0.002L);
        double score = CFG.gpuLoad * loadNorm
                          + CFG.gpuCrit * critNorm
                          + CFG.gpuMem * memNorm
                          - CFG.gpuRelease * releaseNorm
                          + (double)g * 1e-9L;
        if (best < 0 || score < bestScore) {
            best = g;
            bestScore = score;
        }
#endif
    }
    return best;
}

static void admitTasks(int t) {
    ll freeSlots = freeParallelism();
    double pressure = memoryPressure();
    vector<pair<double, int>> order;
    order.reserve(waiting.size());
    for (int id : waiting) order.push_back({taskScore(tasks.at(id), t, freeSlots, pressure), id});
    sort(order.begin(), order.end(), [](const auto &a, const auto &b) {
        if (a.first != b.first) return a.first > b.first;
        return a.second < b.second;
    });
    vector<int> still;
    still.reserve(waiting.size());
    for (const auto &entry : order) {
        Task &task = tasks.at(entry.second);
        int g = chooseGPU(task);
        if (g < 0) {
            still.push_back(task.id);
            continue;
        }
        task.gpu = g;
        gpus[g].reserved += task.totalTensor;
        gpus[g].remainingWork += task.remainingWork;
        gpus[g].criticalLoad += task.criticalPath;
        for (int v = 0; v < task.n; ++v) {
            if (task.pred[v].empty()) {
                task.state[v] = 1;
                ++task.readyCount;
                gpus[g].ready.push_back({task.id, v, t, &task});
            }
        }
    }
    waiting.swap(still);
}

static vector<ReleaseItem> processCompletions(int t) {
    vector<ReleaseItem> releases;
    int finishTime = t + 1;
    while (!runningEvents.empty() && get<0>(runningEvents.top()) == finishTime) {
        auto [f, g, tid, v] = runningEvents.top();
        runningEvents.pop();
        Task &task = tasks.at(tid);
        task.state[v] = 3;
        --gpus[g].running;
        --task.runningCount;
        releases.push_back({g, tid, v, task.input[v], task.output[v]});
        for (int w : task.succ[v]) {
            if (task.state[w] != 0) continue;
            bool allDone = true;
            for (int p : task.pred[w]) {
                if (task.state[p] != 3) {
                    allDone = false;
                    break;
                }
            }
            if (allDone) {
                task.state[w] = 1;
                ++task.readyCount;
                gpus[g].ready.push_back({tid, w, t, &task});
            }
        }
        if (task.remainingNodes == 0) {
            gpus[g].criticalLoad -= task.criticalPath;
        }
    }
    return releases;
}

static void applyReleases(const vector<ReleaseItem> &releases) {
    vector<ll> released(K, 0);
    for (const auto &r : releases) {
        gpus[r.gpu].actualMem -= r.inputSum;
#if E08_EARLY_RESERVE
        Task &task = tasks.at(r.tid);
        ll remainingReserve = max(0LL, task.totalTensor - task.reserveReleased);
        ll reserveRelease = min(remainingReserve, max(r.inputSum, r.outputSum));
        task.reserveReleased += reserveRelease;
        gpus[r.gpu].reserved -= reserveRelease;
#else
        gpus[r.gpu].reserved -= r.inputSum;
#endif
        released[r.gpu] += r.inputSum;
    }
    for (int g = 0; g < K; ++g) {
        if (released[g] == 0) continue;
        int elapsed = max(1, currentTime - gpus[g].lastReleaseTime);
        double instant = (double)released[g] / elapsed;
        gpus[g].releaseRate = 0.75 * gpus[g].releaseRate + 0.25 * instant;
        gpus[g].lastReleaseTime = currentTime;
    }
}

static vector<array<int, 4>> launchReady(int t) {
    vector<array<int, 4>> out;
    ll freeSlots = max(1LL, freeParallelism());
    double pressure = memoryPressure();
#if E08_BASE == 10 || E08_BASE == 11
    unordered_map<int, double> taskPriorities;
#endif
    for (int g = 0; g < K; ++g) {
        if (gpus[g].running >= B) continue;
        vector<ReadyItem> old;
        old.swap(gpus[g].ready);
        priority_queue<ScoredItem> candidates;
        for (const ReadyItem &item : old) {
            const Task &task = *item.task;
            if (task.state[item.v] != 1) continue;
            double taskPriority = 0.0;
#if E08_BASE == 10 || E08_BASE == 11
            if (totalKernelCount <= E08_LARGE_THRESHOLD) {
                auto found = taskPriorities.find(item.tid);
                if (found == taskPriorities.end()) {
                    found = taskPriorities.emplace(
                        item.tid, taskScore(task, currentTime, freeSlots, pressure)).first;
                }
                taskPriority = found->second;
            }
#endif
            candidates.push({item, kernelScore(item, freeSlots, pressure, taskPriority)});
        }
        vector<ReadyItem> deferred;
        while (!candidates.empty() && gpus[g].running < B) {
            ReadyItem item = candidates.top().item;
            candidates.pop();
            Task &task = *item.task;
            int v = item.v;
            if (task.state[v] != 1) continue;
            if (gpus[g].actualMem + task.output[v] > gpus[g].cap) {
                deferred.push_back(item);
                continue;
            }
            task.state[v] = 2;
            if (task.firstStart < 0) task.firstStart = t + 1;
            ++gpus[g].running;
            ++task.runningCount;
            --task.readyCount;
            --task.remainingNodes;
            task.remainingWork -= task.dur[v];
            gpus[g].remainingWork -= task.dur[v];
            gpus[g].actualMem += task.output[v];
            out.push_back({task.id, v + 1, t + 1, g + 1});
            runningEvents.push({t + 1 + task.dur[v], g, task.id, v});
        }
        while (!candidates.empty()) {
            ReadyItem item = candidates.top().item;
            candidates.pop();
            gpus[g].ready.push_back(item);
        }
        for (const ReadyItem &item : deferred) gpus[g].ready.push_back(item);
    }
    return out;
}

static vector<array<int, 4>> fastForward(int startT, ll totalKernels,
                                         ll &scheduled) {
    vector<array<int, 4>> all;
    int sim = startT;
    ll iterations = 0;
    while (scheduled < totalKernels) {
        if (++iterations > totalKernels * 4 + 1000) break;
        currentTime = sim;
        auto releases = processCompletions(sim);
        admitTasks(sim);
        auto decisions = launchReady(sim);
        applyReleases(releases);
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

static void emitDecisions(const vector<array<int, 4>> &decisions) {
    cout << decisions.size() << '\n';
    for (const auto &d : decisions) {
        cout << d[0] << ' ' << d[1] << ' ' << d[2] << ' ' << d[3] << '\n';
    }
    cout.flush();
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
    while (true) {
        int t = 0, incoming = 0;
        if (!(in >> t >> incoming)) break;
        currentTime = t;
        for (int j = 0; j < incoming; ++j) {
            Task task;
            in >> task.id >> task.n >> task.m;
            task.arrival = t;
            task.dur.resize(task.n);
            for (int &x : task.dur) in >> x;
            task.edges.resize(task.m);
            for (Edge &e : task.edges) {
                in >> e.u >> e.v >> e.size;
                --e.u;
                --e.v;
            }
            prepareTask(task);
            int taskId = task.id;
            tasks[taskId] = std::move(task);
            waiting.push_back(taskId);
            ++arrived;
            totalKernels += tasks.at(taskId).n;
        }
        totalKernelCount = totalKernels;
        if (arrived == N) {
            auto decisions = fastForward(t, totalKernels, scheduled);
            emitDecisions(decisions);
            break;
        }

        auto releases = processCompletions(t);
        admitTasks(t);
        auto decisions = launchReady(t);
        applyReleases(releases);
        emitDecisions(decisions);
        scheduled += decisions.size();
    }
    return 0;
}

} // namespace adaptive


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
    ll totalDelta = 0;
    int totalConc = 0;

    void clear() {
        events.clear();
        stateCache.clear();
        totalDelta = 0;
        totalConc = 0;
    }

    pair<ll, int> stateBefore(ll tm) {
        if (events.empty() || tm > events.rbegin()->first) return {totalDelta, totalConc};
        auto cached = stateCache.find(tm);
        if (cached != stateCache.end()) return cached->second;
        ll mem = 0;
        int conc = 0;
        for (const auto &[at, ev] : events) {
            if (at >= tm) break;
            mem += ev.pos - ev.neg;
            conc += ev.conc;
        }
        stateCache.emplace(tm, make_pair(mem, conc));
        return {mem, conc};
    }
};

struct Plan {
    vector<int> start;
    ll duration = 0, peak = 0, peakConc = 0;
    vector<pair<ll, Event>> events;
};

struct Candidate {
    bool ok = false;
    ll cost = INF, completion = INF, first = INF, begin = INF;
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

static void computeCriticalPath(Task &task) {
    task.crit.assign(task.n, 0);
    task.totalTensor = 0;
    for (const Edge &e : task.edges) task.totalTensor += e.size;
    for (int v = task.n - 1; v >= 0; --v) {
        int best = 0;
        for (int w : task.succ[v]) best = max(best, task.crit[w]);
        task.crit[v] = task.dur[v] + best;
    }
}

static Plan makePlan(const Task &task, int variant, int concurrency = -1) {
    Plan plan;
    int limit = concurrency > 0 ? concurrency : B;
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
        rawEvents.push_back({plan.start[e.v] + task.dur[e.v], {0, e.size, 0}});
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
            jump = (tm == begin ? begin + 1 : tm);
            return false;
        }
    }
    if (bad) { jump = end + 1; return false; }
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

static Candidate evaluateTask(const Task &task, int currentT) {
    Candidate best;
    static constexpr int smallVariants[] = {0, 1, 2, 3, 4, 5, 6, 7};
    static constexpr int denseVariants[] = {0, 3, 6};
    bool dense = task.n >= 200 || task.m >= 600;
    const int *variants = dense ? denseVariants : smallVariants;
    int variantCount = dense ? 3 : 8;
    vector<Plan> plans;
    plans.reserve(variantCount);
    for (int i = 0; i < variantCount; ++i) plans.push_back(makePlan(task, variants[i]));
    for (int v = 0; v < (int)plans.size(); ++v) {
        const Plan &plan = plans[v];
        for (int g = 0; g < K; ++g) {
            if (plan.peak > gpus[g].cap || plan.peakConc > B) continue;
            ll begin = earliestProfileFit(gpus[g], plan, (ll)currentT + 1);
            if (begin >= INF) continue;
            ll completion = begin + plan.duration - 1;
            ll first = begin - task.arrival;
            ll nm = max(globalMakespan, completion), nf = max(globalMaxFirst, first);
            ll cost = (completion - task.arrival) + (nm - globalMakespan) + (nf - globalMaxFirst);
            if (!best.ok || cost < best.cost ||
                (cost == best.cost && completion < best.completion) ||
                (cost == best.cost && completion == best.completion && capacities[g] < capacities[best.gpu]) ||
                (cost == best.cost && completion == best.completion && capacities[g] == capacities[best.gpu] && begin < best.begin)) {
                best.ok = true; best.cost = cost; best.completion = completion; best.first = first;
                best.begin = begin; best.gpu = g; best.variant = variants[v]; best.plan = plan;
            }
        }
    }
    return best;
}

static Candidate evaluateTaskFast(const Task &task, int currentT) {
    Candidate best;
    Plan plan = makePlan(task, 0);
    for (int g = 0; g < K; ++g) {
        if (plan.peak > gpus[g].cap || plan.peakConc > B) continue;
        ll begin = earliestProfileFit(gpus[g], plan, (ll)currentT + 1);
        if (begin >= INF) continue;
        ll completion = begin + plan.duration - 1;
        ll first = begin - task.arrival;
        ll nm = max(globalMakespan, completion), nf = max(globalMaxFirst, first);
        ll cost = (completion - task.arrival) + (nm - globalMakespan) + (nf - globalMaxFirst);
        if (!best.ok || cost < best.cost ||
            (cost == best.cost && completion < best.completion) ||
            (cost == best.cost && completion == best.completion && capacities[g] < capacities[best.gpu])) {
            best.ok = true; best.cost = cost; best.completion = completion; best.first = first;
            best.begin = begin; best.gpu = g; best.variant = 0; best.plan = plan;
        }
    }
    return best.ok ? best : evaluateTask(task, currentT);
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
}

static void rebuildCalendars(const vector<Commit> &committed) {
    for (auto &gpu : gpus) gpu.clear();
    for (const auto &c : committed) addPlanToCalendars(c.cand);
}

static void replan(vector<Task> &pending, vector<Candidate> &candidates, const vector<Commit> &committed, int currentT) {
    rebuildCalendars(committed);
    ll savedMakespan = globalMakespan, savedMaxFirst = globalMaxFirst;
    sort(pending.begin(), pending.end(), [](const Task &a, const Task &b) {
        if (a.totalTensor != b.totalTensor) return a.totalTensor < b.totalTensor;
        return a.id < b.id;
    });
    candidates.assign(pending.size(), Candidate());
    for (int i = 0; i < (int)pending.size(); ++i) {
        Candidate best = evaluateTask(pending[i], currentT);
        if (!best.ok) best = fallbackCandidate(pending[i], currentT);
        candidates[i] = best;
        addPlanToCalendars(best);
        globalMakespan = max(globalMakespan, best.completion);
        globalMaxFirst = max(globalMaxFirst, best.first);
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
        Candidate best = evaluateTaskFast(pending[i], currentT);
        if (!best.ok) best = fallbackCandidate(pending[i], currentT);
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
            if (!fastMode && (double)clock() / CLOCKS_PER_SEC - cpuStart > 0.20) {
                fastMode = true;
                dirty = false;
            }
            if (fastMode) {
                appendFast(pending, candidates, oldPendingCount, t);
                dirty = false;
            } else {
                replan(pending, candidates, committed, t);
                dirty = false;
            }
        }
        if (dirty && !fastMode) {
            replan(pending, candidates, committed, t);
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
        ll fv = (ll)sv + p.nodes[e.v].dur;
        if (gu == gv) {
            events[gu].push_back({su, e.size, 0, 0});
            events[gu].push_back({fv, 0, e.size, 0});
        } else {
            events[gu].push_back({su, e.size, 0, 0});
            events[gu].push_back({sv + 1, 0, e.size, 0});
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
                           const Schedule *prefix = nullptr, int prefixEnd = 0) {
    Simulation result;
    int total = (int)p.nodes.size();
    Schedule &s = result.schedule;
    s.start.assign(total, -1);
    s.gpu.assign(total, -1);
    vector<int> prefixTimes;
    if (prefix) {
        for (int i = 0; i < total; ++i) {
            if (prefix->start[i] <= prefixEnd) prefixTimes.push_back(prefix->start[i]);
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
                releases.push({finish, g, e.size});
            } else {
                releases.push({now + 1, pg, e.size});
                releases.push({finish, g, e.size});
            }
        }
        return true;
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
                    if (prefix->start[i] == now) forced.push_back(i);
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
        } else {
            sort(ready.begin(), ready.end(), better);
            vector<int> deferred;
            for (int i : ready) {
                if (state[i] != 1) continue;
                int g = chooseGPU(i);
                if (g < 0 || !launchNode(i, g)) {
                    deferred.push_back(i);
                    continue;
                }
            }
            ready.swap(deferred);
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
    for (int x : s.start) if (x > 1 && x < s.makespan) times.push_back(x);
    sort(times.begin(), times.end());
    times.erase(unique(times.begin(), times.end()), times.end());
    for (int pct = 5; pct < 100; pct += 5) {
        int x = (int)((ll)s.makespan * pct / 100);
        if (x > 1 && x < s.makespan) times.push_back(x);
    }
    sort(times.begin(), times.end());
    times.erase(unique(times.begin(), times.end()), times.end());
    return times;
}

static void addToBeam(vector<Schedule> &beam, const Schedule &cand, size_t width) {
    if (beam.size() >= width && cand.value >= beam.back().value) return;
    for (const Schedule &s : beam) if (s.value == cand.value) return;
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
    int budgetMs = min(800, max(1, offlineBudgetMs));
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

    const size_t beamWidth = (size_t)max(1, envInt("ADV_BEAM_WIDTH", 8));
    vector<Schedule> beam;
    auto consider = [&](Simulation &&cand, bool keepInBeam) {
        if (!cand.ok) return;
        if (!keepInBeam && cand.schedule.value >= best.value) return;
        if (keepInBeam && cand.schedule.value >= best.value && beam.size() >= beamWidth &&
            cand.schedule.value >= beam.back().value) return;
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

    long long totalNodes = 0;
    long long totalDur = 0;
    for (int j = 0; j < incoming; ++j) {
        int id, n, m;
        std::cin >> id >> n >> m;
        in.prefix.push_back(to_string(id));
        in.prefix.push_back(to_string(n));
        in.prefix.push_back(to_string(m));
        totalNodes += n;
        for (int v = 0; v < n; ++v) {
            int d;
            std::cin >> d;
            totalDur += d;
            in.prefix.push_back(to_string(d));
        }
        for (int e = 0; e < m; ++e) {
            int u, v, s;
            std::cin >> u >> v >> s;
            in.prefix.push_back(to_string(u));
            in.prefix.push_back(to_string(v));
            in.prefix.push_back(to_string(s));
        }
    }

    bool allAtOnce = (t == 0 && incoming == N);
    offline::offlineBudgetMs = (totalNodes > 20000 || totalDur > 500000) ? 350 : 650;
    offline::offlineAttemptOverride = totalDur > 500000 ? (K >= 4 ? 2 : 0) : -1;
    if (allAtOnce) {
        return offline::offline_main(N, K, B);
    }

    if (K == 1 && (B == 2 || B == 3)) return adaptive::adaptive_main(N, K, B);
    if (N <= 50) return rolling::rolling_main(N, K, B);
    if (N <= 100 && B >= 16) return rolling::rolling_main(N, K, B);
    if (N <= 200 && B >= 64) return rolling::rolling_main(N, K, B);
    return adaptive::adaptive_main(N, K, B);
}

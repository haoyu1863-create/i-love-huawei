#include <bits/stdc++.h>
using namespace std;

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
        cin >> capacities[g];
        gpus[g].cap = capacities[g];
    }

    int arrived = 0;
    ll totalKernels = 0, scheduled = 0;
    while (true) {
        int t = 0, incoming = 0;
        if (!(cin >> t >> incoming)) break;
        currentTime = t;
        for (int j = 0; j < incoming; ++j) {
            Task task;
            cin >> task.id >> task.n >> task.m;
            task.arrival = t;
            task.dur.resize(task.n);
            for (int &x : task.dur) cin >> x;
            task.edges.resize(task.m);
            for (Edge &e : task.edges) {
                cin >> e.u >> e.v >> e.size;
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

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int N, K, B;
    if (!(cin >> N >> K >> B)) return 0;
    return adaptive::adaptive_main(N, K, B);
}

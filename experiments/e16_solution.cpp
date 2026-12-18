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

#ifndef E16_HORIZON
#define E16_HORIZON 8
#endif
#ifndef E16_PARTIAL_MAX_NODES
#define E16_PARTIAL_MAX_NODES 512
#endif
#ifndef E16_FAST_AFTER_MS
#define E16_FAST_AFTER_MS 200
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
    vector<char> committed;
    vector<int> committedStart;
    vector<int> committedGpu;
    int lockedGpu = -1;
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
    ll duration = 0, firstOffset = 0, peak = 0, peakConc = 0;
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

struct ArchivedEvent {
    int gpu;
    ll at;
    Event ev;
};

static int K, B;
static vector<ll> capacities;
static vector<GPU> gpus;
static vector<ArchivedEvent> committedEvents;
static vector<ll> partialReservations;
static clock_t rollingCpuStart = 0;
static bool rollingBudgetHit = false;
static ll globalMakespan = 0, globalMaxFirst = 0;

static void computeCriticalPath(Task &task) {
    task.crit.assign(task.n, 0);
    task.totalTensor = 0;
    task.sumDur = 0;
    task.criticalPath = 0;
    for (int d : task.dur) task.sumDur += d;
    for (const Edge &e : task.edges) task.totalTensor += e.size;
    for (int v = task.n - 1; v >= 0; --v) {
        int best = 0;
        for (int w : task.succ[v]) best = max(best, task.crit[w]);
        task.crit[v] = task.dur[v] + best;
        task.criticalPath = max(task.criticalPath, (ll)task.crit[v]);
    }
    task.estimatedRemaining = max(task.criticalPath, (task.sumDur + B - 1) / B);
}

static Plan makePlan(const Task &task, int variant, int concurrency, int baseTime) {
    Plan plan;
    int limit = concurrency > 0 ? concurrency : B;
    plan.concurrency = limit;
    plan.start.assign(task.n, -1);
    vector<int> indeg(task.n, 0);
    vector<ll> release(task.n, 0);
    int remaining = 0;
    for (int v = 0; v < task.n; ++v) {
        if (!task.committed.empty() && task.committed[v]) continue;
        ++remaining;
        for (int p : task.pred[v]) {
            if (!task.committed.empty() && task.committed[p]) {
                release[v] = max(release[v], (ll)task.committedStart[p] + task.dur[p] - baseTime);
            } else {
                ++indeg[v];
            }
        }
    }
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
    using ReleaseItem = pair<ll, int>;
    priority_queue<ReleaseItem, vector<ReleaseItem>, greater<ReleaseItem>> releaseEvents;
    for (int v = 0; v < task.n; ++v) {
        if ((!task.committed.empty() && task.committed[v]) || indeg[v] != 0) continue;
        releaseEvents.push({release[v], v});
    }
    using RunItem = pair<int, int>;
    priority_queue<RunItem, vector<RunItem>, greater<RunItem>> running;
    int time = 0, done = 0, runningCount = 0;
    while (done < remaining) {
        while (!running.empty() && running.top().first == time) {
            int v = running.top().second; running.pop();
            --runningCount; ++done;
            for (int w : task.succ[v]) {
                if (!task.committed.empty() && task.committed[w]) continue;
                if (--indeg[w] == 0) releaseEvents.push({max(release[w], (ll)time), w});
            }
        }
        while (!releaseEvents.empty() && releaseEvents.top().first <= time) {
            int v = releaseEvents.top().second; releaseEvents.pop();
            ready.push({-key[v], v});
        }
        while (!ready.empty() && runningCount < limit) {
            int v = ready.top().second; ready.pop();
            plan.start[v] = time;
            running.push({time + task.dur[v], v});
            ++runningCount;
        }
        if (done == remaining) break;
        ll next = INF;
        if (!running.empty()) next = running.top().first;
        if (!releaseEvents.empty()) next = min(next, releaseEvents.top().first);
        if (next <= time || next >= INF) break;
        time = (int)next;
    }
    int minStart = INT_MAX, maxFinish = INT_MIN;
    for (int v = 0; v < task.n; ++v) {
        if (!task.committed.empty() && task.committed[v]) continue;
        minStart = min(minStart, plan.start[v]);
        maxFinish = max(maxFinish, plan.start[v] + task.dur[v]);
    }
    if (remaining == 0) return plan;
    plan.duration = (ll)maxFinish - minStart;
    plan.firstOffset = minStart;
    vector<pair<ll, Event>> rawEvents;
    rawEvents.reserve(2 * (task.edges.size() + task.n));
    for (const Edge &e : task.edges) {
        bool freeU = task.committed.empty() || !task.committed[e.u];
        bool freeV = task.committed.empty() || !task.committed[e.v];
        if (freeU && freeV) {
            rawEvents.push_back({plan.start[e.u], {e.size, 0, 0}});
            rawEvents.push_back({plan.start[e.v] + task.dur[e.v] - 1, {0, e.size, 0}});
        } else if (!freeU && freeV) {
            rawEvents.push_back({plan.start[e.v] + task.dur[e.v] - 1, {0, e.size, 0}});
        }
    }
    for (int v = 0; v < task.n; ++v) {
        if (!task.committed.empty() && task.committed[v]) continue;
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
    ll span = plan.firstOffset + plan.duration;
    ll end = begin + span;
    auto [mem, conc] = gpu.stateBefore(begin);
    auto gi = gpu.events.lower_bound(begin);
    size_t pi = 0;
    bool bad = false;
    while ((gi != gpu.events.end() && gi->first <= end) ||
           (pi < plan.events.size() && plan.events[pi].first <= span)) {
        ll tm = INF;
        if (gi != gpu.events.end() && gi->first <= end) tm = min(tm, gi->first);
        if (pi < plan.events.size() && plan.events[pi].first <= span) {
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

static bool rollingBudgetExceeded() {
    if (rollingBudgetHit) return true;
    double elapsed = (double)(clock() - rollingCpuStart) / CLOCKS_PER_SEC;
    if (elapsed >= E16_FAST_AFTER_MS / 1000.0) {
        rollingBudgetHit = true;
        return true;
    }
    return false;
}

static Candidate evaluateTask(const Task &task, int currentT) {
    Candidate best;
    static constexpr int smallVariants[] = {0, 1, 2, 3, 4, 5, 6, 7};
    static constexpr int denseVariants[] = {0, 3, 6};
    bool dense = task.n >= 200 || task.m >= 600;
    const int *variants = dense ? denseVariants : smallVariants;
    int variantCount = dense ? 3 : 8;
    vector<int> limits;
#if E14_A2
    limits.push_back(1);
    while (limits.back() * 2 < B) limits.push_back(limits.back() * 2);
    if (limits.back() != B) limits.push_back(B);
#else
    limits.push_back(B);
#endif
    for (int vi = 0; vi < variantCount; ++vi) {
        if (rollingBudgetExceeded()) break;
        for (int limit : limits) {
            if (rollingBudgetExceeded()) break;
            Plan plan = makePlan(task, variants[vi], limit, currentT + 1);
            for (int g = 0; g < K; ++g) {
                if (rollingBudgetExceeded()) break;
                if (task.lockedGpu >= 0 && g != task.lockedGpu) continue;
                if (plan.peak > gpus[g].cap || plan.peakConc > B) continue;
                ll begin = earliestProfileFit(gpus[g], plan, (ll)currentT + 1);
                if (begin >= INF) continue;
                Candidate next;
                next.ok = true;
                next.completion = begin + plan.firstOffset + plan.duration - 1;
                next.first = begin + plan.firstOffset - task.arrival;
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

static Candidate evaluateTaskFast(const Task &task, int currentT) {
    Candidate best;
    Plan plan = makePlan(task, 0, B, currentT + 1);
    for (int g = 0; g < K; ++g) {
        if (task.lockedGpu >= 0 && g != task.lockedGpu) continue;
        if (plan.peak > gpus[g].cap || plan.peakConc > B) continue;
        ll begin = earliestProfileFit(gpus[g], plan, (ll)currentT + 1);
        if (begin >= INF) continue;
        ll completion = begin + plan.firstOffset + plan.duration - 1;
        ll first = begin + plan.firstOffset - task.arrival;
        ll nm = max(globalMakespan, completion), nf = max(globalMaxFirst, first);
        ll cost = (completion - task.arrival) + (nm - globalMakespan) + (nf - globalMaxFirst);
        if (!best.ok || cost < best.cost ||
            (cost == best.cost && completion < best.completion) ||
            (cost == best.cost && completion == best.completion && capacities[g] < capacities[best.gpu])) {
            best.ok = true; best.cost = cost; best.completion = completion; best.first = first;
            best.begin = begin; best.gpu = g; best.variant = 0; best.plan = plan;
        }
    }
    return best.ok || rollingBudgetExceeded() ? best : evaluateTask(task, currentT);
}

static Candidate fallbackCandidate(const Task &task, int currentT) {
    Candidate best;
    best.plan = makePlan(task, 3, 1, currentT + 1);
    for (int g = 0; g < K; ++g) {
        if (task.lockedGpu >= 0 && g != task.lockedGpu) continue;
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
        for (int g = 0; g < K; ++g) if ((task.lockedGpu < 0 || g == task.lockedGpu) &&
                                      best.plan.peak <= gpus[g].cap && best.plan.peakConc <= B) {
            best.gpu = g;
            if (!gpus[g].events.empty()) last = max(last, gpus[g].events.rbegin()->first);
            break;
        }
        best.begin = max(last + 1, (ll)currentT + 1);
    }
    best.completion = best.begin + best.plan.firstOffset + best.plan.duration - 1;
    best.first = best.begin + best.plan.firstOffset - task.arrival;
    return best;
}

static void addCalendarEvent(int g, ll at, const Event &ev, bool archive) {
    if (ev.empty()) return;
    GPU &gpu = gpus[g];
    Event &dst = gpu.events[at];
    dst.pos += ev.pos;
    dst.neg += ev.neg;
    dst.conc += ev.conc;
    gpu.totalDelta += ev.pos - ev.neg;
    gpu.totalConc += ev.conc;
    if (archive) committedEvents.push_back({g, at, ev});
    if (dst.empty()) gpu.events.erase(at);
}

static void addPlanToCalendars(const Candidate &cand, bool archive = false) {
    GPU &gpu = gpus[cand.gpu];
    for (const auto &[rt, ev] : cand.plan.events) {
        addCalendarEvent(cand.gpu, cand.begin + rt, ev, archive);
    }
    gpu.stateCache.clear();
    gpu.rebuildIndex();
}

static void rebuildCalendars() {
    for (auto &gpu : gpus) gpu.clear();
    for (const auto &c : committedEvents) addCalendarEvent(c.gpu, c.at, c.ev, false);
    for (auto &gpu : gpus) gpu.rebuildIndex();
}

static void replan(vector<Task> &pending, vector<Candidate> &candidates, int currentT, bool sortPending) {
    rebuildCalendars();
    ll savedMakespan = globalMakespan, savedMaxFirst = globalMaxFirst;
    if (sortPending) {
        sort(pending.begin(), pending.end(), [](const Task &a, const Task &b) {
            return e15AdmissionLess(a, b);
        });
    }
    stable_partition(pending.begin(), pending.end(), [](const Task &task) {
        return task.lockedGpu >= 0;
    });
    candidates.assign(pending.size(), Candidate());
    for (int i = 0; i < (int)pending.size(); ++i) {
        Candidate best = rollingBudgetExceeded() ? evaluateTaskFast(pending[i], currentT)
                                                 : evaluateTask(pending[i], currentT);
        if (!best.ok) best = fallbackCandidate(pending[i], currentT);
        candidates[i] = best;
        addPlanToCalendars(best);
        globalMakespan = max(globalMakespan, best.completion);
        globalMaxFirst = max(globalMaxFirst, best.first);
    }
    globalMakespan = savedMakespan;
    globalMaxFirst = savedMaxFirst;
}

static void appendFast(vector<Task> &pending, vector<Candidate> &candidates, int currentT) {
    rebuildCalendars();
    ll savedMakespan = globalMakespan, savedMaxFirst = globalMaxFirst;
    candidates.clear();
    candidates.reserve(pending.size());
    for (Task &task : pending) {
        Candidate best = evaluateTaskFast(task, currentT);
        if (!best.ok) best = fallbackCandidate(task, currentT);
        candidates.push_back(best);
        addPlanToCalendars(best);
        globalMakespan = max(globalMakespan, best.completion);
        globalMaxFirst = max(globalMaxFirst, best.first);
    }
    globalMakespan = savedMakespan;
    globalMaxFirst = savedMaxFirst;
}

static bool commitKernels(Task &task, const Candidate &cand, const vector<int> &nodes,
                          vector<array<int, 4>> &decisions, ll &committedFirst,
                          ll &committedCompletion) {
    if (nodes.empty() || cand.gpu < 0 || cand.gpu >= K) return false;
    if (task.lockedGpu >= 0 && task.lockedGpu != cand.gpu) return false;
    vector<char> isNew(task.n, 0);
    for (int v : nodes) {
        if (v < 0 || v >= task.n || task.committed[v] || cand.plan.start[v] < 0) return false;
        if (cand.begin + cand.plan.start[v] <= 0) return false;
        isNew[v] = 1;
    }
    for (int v : nodes) {
        for (int p : task.pred[v]) {
            if (task.committed[p]) {
                if (task.committedGpu[p] != cand.gpu) return false;
            } else if (!isNew[p]) {
                return false;
            }
        }
    }
    committedFirst = INF;
    committedCompletion = 0;
    for (int v : nodes) {
        ll start = cand.begin + cand.plan.start[v];
        task.committed[v] = 1;
        task.committedStart[v] = (int)start;
        task.committedGpu[v] = cand.gpu;
        task.lockedGpu = cand.gpu;
        committedFirst = min(committedFirst, start - task.arrival);
        committedCompletion = max(committedCompletion, start + task.dur[v] - 1);
        decisions.push_back({task.id, v + 1, (int)start, cand.gpu + 1});
    }
    for (int v : nodes) {
        ll start = task.committedStart[v];
        addCalendarEvent(cand.gpu, start, {0, 0, 1}, true);
        addCalendarEvent(cand.gpu, start + task.dur[v], {0, 0, -1}, true);
    }
    for (const Edge &e : task.edges) {
        if (isNew[e.u]) {
            ll sourceStart = task.committedStart[e.u];
            if (isNew[e.v]) {
                ll release = (ll)task.committedStart[e.v] + task.dur[e.v] - 1;
                addCalendarEvent(cand.gpu, sourceStart, {e.size, 0, 0}, true);
                addCalendarEvent(cand.gpu, release, {0, e.size, 0}, true);
            } else if (!task.committed[e.v]) {
                addCalendarEvent(cand.gpu, sourceStart, {e.size, 0, 0}, true);
            }
        } else if (task.committed[e.u] && isNew[e.v]) {
            ll release = (ll)task.committedStart[e.v] + task.dur[e.v] - 1;
            addCalendarEvent(cand.gpu, release, {0, e.size, 0}, true);
        }
    }
    gpus[cand.gpu].stateCache.clear();
    gpus[cand.gpu].rebuildIndex();
    return true;
}

static bool partialCommitFeasible(const Task &task, const Candidate &cand,
                                  const vector<int> &nodes, int currentT) {
    if (!cand.ok || cand.gpu < 0 || cand.gpu >= K) return false;
    if (task.lockedGpu >= 0 && task.lockedGpu != cand.gpu) return false;
    vector<char> selected(task.n, 0);
    for (int v : nodes) {
        if (v < 0 || v >= task.n || task.committed[v] || cand.plan.start[v] < 0) return false;
        ll start = cand.begin + cand.plan.start[v];
        if (start < currentT + 1) return false;
        selected[v] = 1;
    }
    for (int v : nodes) {
        ll start = cand.begin + cand.plan.start[v];
        for (int p : task.pred[v]) {
            if (task.committed[p]) {
                if ((ll)task.committedStart[p] + task.dur[p] > start) return false;
            } else if (!selected[p]) {
                return false;
            }
        }
    }
    return true;
}

static bool partialProfileFits(const Task &task, const Candidate &cand,
                               const vector<int> &nodes) {
    if (cand.gpu < 0 || cand.gpu >= K || nodes.empty()) return false;
    vector<char> isNew(task.n, 0);
    vector<pair<ll, Event>> raw;
    for (int v : nodes) {
        if (v < 0 || v >= task.n || task.committed[v] || cand.plan.start[v] < 0) return false;
        isNew[v] = 1;
        ll start = cand.plan.start[v];
        raw.push_back({start, {0, 0, 1}});
        raw.push_back({start + task.dur[v], {0, 0, -1}});
    }
    for (const Edge &e : task.edges) {
        if (isNew[e.u]) {
            ll sourceStart = cand.plan.start[e.u];
            if (isNew[e.v]) {
                ll release = (ll)cand.plan.start[e.v] + task.dur[e.v] - 1;
                raw.push_back({sourceStart, {e.size, 0, 0}});
                raw.push_back({release, {0, e.size, 0}});
            } else if (!task.committed[e.v]) {
                raw.push_back({sourceStart, {e.size, 0, 0}});
            }
        } else if (task.committed[e.u] && isNew[e.v]) {
            ll release = (ll)cand.plan.start[e.v] + task.dur[e.v] - 1;
            raw.push_back({release, {0, e.size, 0}});
        }
    }
    sort(raw.begin(), raw.end(), [](const auto &a, const auto &b) {
        return a.first < b.first;
    });
    Plan profile;
    for (const auto &[at, ev] : raw) {
        if (profile.events.empty() || profile.events.back().first != at) {
            profile.events.push_back({at, ev});
        } else {
            Event &dst = profile.events.back().second;
            dst.pos += ev.pos;
            dst.neg += ev.neg;
            dst.conc += ev.conc;
        }
        profile.duration = max(profile.duration, at);
    }
    if (!gpus[cand.gpu].events.empty()) {
        profile.duration = max(profile.duration, gpus[cand.gpu].events.rbegin()->first - cand.begin);
    }
    ll jump = cand.begin + 1;
    return profileFits(gpus[cand.gpu], profile, cand.begin, jump);
}

int rolling_main(int N, int K_, int B_) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    K = K_;
    B = B_;
    capacities.resize(K); gpus.resize(K);
    partialReservations.assign(K, 0);
    for (int g = 0; g < K; ++g) { in >> capacities[g]; gpus[g].cap = capacities[g]; }

    vector<Task> pending;
    vector<Candidate> candidates;
    int arrived = 0;
    bool dirty = true;
    bool fastMode = false;
    bool calendarsExact = true;
    rollingCpuStart = clock();
    rollingBudgetHit = false;
    while (true) {
        int t = 0, incoming = 0;
        if (!(in >> t >> incoming)) break;
        if (incoming > 0) {
            for (int j = 0; j < incoming; ++j) {
                Task task;
                in >> task.id >> task.n >> task.m;
                task.arrival = t;
                task.dur.resize(task.n);
                for (int &x : task.dur) in >> x;
                task.edges.resize(task.m);
                task.pred.assign(task.n, {}); task.succ.assign(task.n, {});
                task.committed.assign(task.n, 0);
                task.committedStart.assign(task.n, -1);
                task.committedGpu.assign(task.n, -1);
                for (Edge &e : task.edges) {
                    in >> e.u >> e.v >> e.size; --e.u; --e.v;
                    task.pred[e.v].push_back(e.u); task.succ[e.u].push_back(e.v);
                }
                computeCriticalPath(task);
                pending.push_back(std::move(task));
                ++arrived;
            }
            bool enterFast = false;
            if (!fastMode && rollingBudgetExceeded()) {
                fastMode = true;
                enterFast = true;
                dirty = false;
            }
            if (fastMode) {
                if (dirty || enterFast) replan(pending, candidates, t, true);
                else appendFast(pending, candidates, t);
                dirty = false;
                calendarsExact = false;
            } else {
                replan(pending, candidates, t, true);
                dirty = false;
                calendarsExact = false;
            }
        }
        if (dirty) {
            replan(pending, candidates, t, false);
            dirty = false;
            calendarsExact = false;
        }

        if (arrived == N) {
            vector<array<int, 4>> decisions;
            for (int i = 0; i < (int)pending.size(); ++i) {
                const Task &task = pending[i];
                const Candidate &cand = candidates[i];
                for (int v = 0; v < task.n; ++v) {
                    if (task.committed[v]) continue;
                    decisions.push_back({task.id, v + 1, (int)(cand.begin + cand.plan.start[v]), cand.gpu + 1});
                }
            }
            cout << decisions.size() << '\n';
            for (auto &d : decisions) cout << d[0] << ' ' << d[1] << ' ' << d[2] << ' ' << d[3] << '\n';
            cout.flush();
            break;
        }

        vector<array<int, 4>> decisions;
        bool mayCommit = false;
        for (size_t i = 0; i < pending.size() && !mayCommit; ++i) {
            const Task &task = pending[i];
            const Candidate &cand = candidates[i];
            int remaining = 0, due = 0;
            for (int v = 0; v < task.n; ++v) {
                if (task.committed[v] || cand.plan.start[v] < 0) continue;
                ++remaining;
                ll start = cand.begin + cand.plan.start[v];
                if (start >= t + 1 && start <= (ll)t + E16_HORIZON) ++due;
            }
            if (cand.begin <= t + 1 || (!fastMode && task.n <= E16_PARTIAL_MAX_NODES &&
                                         due > 0 && due < remaining)) mayCommit = true;
        }
        if (mayCommit && !calendarsExact) {
            rebuildCalendars();
            calendarsExact = true;
        }
        size_t kept = 0;
        for (size_t i = 0; i < pending.size(); ++i) {
            Task &task = pending[i];
            Candidate &cand = candidates[i];
            int remaining = 0;
            bool stale = false;
            for (int v = 0; v < task.n; ++v) {
                if (task.committed[v]) continue;
                ++remaining;
                if (cand.plan.start[v] < 0 || cand.begin + cand.plan.start[v] < t + 1) stale = true;
            }
            if (stale) {
                dirty = true;
                if (kept != i) {
                    pending[kept] = std::move(pending[i]);
                    candidates[kept] = std::move(candidates[i]);
                }
                ++kept;
                continue;
            }
            vector<int> due;
            ll cutoff = (ll)t + E16_HORIZON;
            for (int v = 0; v < task.n; ++v) {
                if (task.committed[v]) continue;
                ll start = cand.begin + cand.plan.start[v];
                if (start >= t + 1 && start <= cutoff) due.push_back(v);
            }
            bool wasPartial = task.lockedGpu >= 0;
            bool canHorizon = !fastMode && E16_HORIZON > 0 && task.n <= E16_PARTIAL_MAX_NODES;
            ll reserveAdd = wasPartial ? 0 : task.totalTensor;
            bool partialSafe = cand.gpu >= 0 && cand.gpu < K &&
                               task.totalTensor <= gpus[cand.gpu].cap &&
                               partialReservations[cand.gpu] + reserveAdd <= gpus[cand.gpu].cap;
            bool startsNow = cand.begin <= t + 1;
            vector<int> commitNodes;
            if (canHorizon && !due.empty()) {
                if ((int)due.size() == remaining) {
                    if (startsNow) commitNodes = std::move(due);
                } else if (partialSafe && partialCommitFeasible(task, cand, due, t) &&
                           partialProfileFits(task, cand, due)) {
                    commitNodes = std::move(due);
                } else if (startsNow) {
                    for (int v = 0; v < task.n; ++v) if (!task.committed[v]) commitNodes.push_back(v);
                }
            } else if (startsNow) {
                for (int v = 0; v < task.n; ++v) if (!task.committed[v]) commitNodes.push_back(v);
            }
            bool didCommit = false;
            if (!commitNodes.empty() && cand.gpu >= 0 && cand.gpu < K) {
                ll jump = cand.begin + 1;
                if (profileFits(gpus[cand.gpu], cand.plan, cand.begin, jump)) {
                    ll first = INF, completion = 0;
                    if (commitKernels(task, cand, commitNodes, decisions, first, completion)) {
                        globalMakespan = max(globalMakespan, completion);
                        globalMaxFirst = max(globalMaxFirst, first);
                        didCommit = true;
                    }
                } else {
                    dirty = true;
                }
            }
            int after = 0;
            for (int v = 0; v < task.n; ++v) if (!task.committed[v]) ++after;
            if (didCommit && wasPartial && after == 0) partialReservations[cand.gpu] -= task.totalTensor;
            if (didCommit && !wasPartial && after > 0) partialReservations[cand.gpu] += task.totalTensor;
            if (after > 0) {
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
                releases.push({finish - 1, g, e.size});
            } else {
                releases.push({now, pg, e.size});
                releases.push({finish - 1, g, e.size});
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
    // Keep the hard online runtime cap on larger rolling candidates.
    if (N <= 100 && B >= 16) return adaptive::adaptive_main(N, K, B);
    if (N <= 200 && B >= 64) return rolling::rolling_main(N, K, B);
    return adaptive::adaptive_main(N, K, B);
}

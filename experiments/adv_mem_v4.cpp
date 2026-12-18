#include <bits/stdc++.h>
using namespace std;

#define READY_MODE 2
#define ADMIT_MODE 1
#define SORT_MODE 6

namespace adaptive {


using ll = long long;
static constexpr ll INF = (1LL << 60);

struct TokenInput {
    size_t pos = 0;
    bool fail = false;
    bool read(string &s) {
        if (!(cin >> s)) { fail = true; return false; }
        return true;
    }
    template <class T> TokenInput &operator>>(T &value) {
        string s;
        if (!read(s)) { fail = true; return *this; }
        if constexpr (is_integral_v<T>) {
            char *end = nullptr;
            errno = 0;
            long long x = strtoll(s.c_str(), &end, 10);
            if (end == s.c_str() || errno != 0) fail = true;
            else value = static_cast<T>(x);
        } else {
            istringstream ss(s);
            if (!(ss >> value)) fail = true;
        }
        return *this;
    }
    explicit operator bool() const { return !fail; }
};
static TokenInput in;

struct Edge { int u, v, size; };
struct Event {
    ll pos = 0, neg = 0;
    int dc = 0;
};
struct Batch {
    int time = 0;
    vector<int> nodes;
};
struct Plan {
    vector<int> start;
    vector<Batch> batches;
    ll duration = 0;
    ll peak = 0;
    int peakConc = 0;
};
struct Task {
    int id = 0, n = 0, m = 0, arrival = 0;
    vector<int> dur;
    vector<Edge> edges;
    vector<vector<int>> pred, succ;
    vector<int> crit;
    vector<ll> inSum, outSum;
    ll totalTensor = 0, sumDur = 0;
    bool planned = false;
    vector<Plan> plans;
    ll peak = 0;
    ll reserved = 0;
    ll liveMem = 0;
    ll releasedNow = 0;
    int gpu = -1;
    int runningNodes = 0;
    int doneNodes = 0;
    vector<char> state; // 0 waiting, 1 ready, 2 running, 3 done
    bool admitted = false;
};
struct GPU {
    ll cap = 0;
    ll reserved = 0;
    ll actualMem = 0;
    ll remainingWork = 0;
    int running = 0;
    priority_queue<pair<int, int>> ready;
};
struct ActiveTask {
    int tid = -1, gpu = -1;
};

static int K, B;
static vector<ll> capacities;
static vector<GPU> gpus;
static unordered_map<int, Task> tasks;
static vector<int> waiting;
static vector<ActiveTask> active;
static priority_queue<tuple<int, int, int, int>, vector<tuple<int, int, int, int>>, greater<tuple<int, int, int, int>>> runningEvents;
static vector<ll> releasedAtLaunch;
static ll scheduled = 0, totalKernels = 0;

static void prepareTask(Task &task) {
    task.pred.assign(task.n, {});
    task.succ.assign(task.n, {});
    task.inSum.assign(task.n, 0);
    task.outSum.assign(task.n, 0);
    task.state.assign(task.n, 0);
    task.totalTensor = task.sumDur = 0;
    for (int d : task.dur) task.sumDur += d;
    for (const Edge &e : task.edges) {
        task.pred[e.v].push_back(e.u);
        task.succ[e.u].push_back(e.v);
        task.inSum[e.v] += e.size;
        task.outSum[e.u] += e.size;
        task.totalTensor += e.size;
    }
    task.crit.assign(task.n, 0);
    for (int v = task.n - 1; v >= 0; --v) {
        int best = 0;
        for (int w : task.succ[v]) best = max(best, task.crit[w]);
        task.crit[v] = task.dur[v] + best;
    }
}

static Plan makePlan(const Task &task, int variant) {
    Plan plan;
    plan.start.assign(task.n, -1);
    vector<int> indeg(task.n);
    for (int v = 0; v < task.n; ++v) indeg[v] = (int)task.pred[v].size();
    vector<ll> key(task.n);
    for (int v = 0; v < task.n; ++v) {
        switch (variant) {
            case 0: key[v] = (ll)task.crit[v] * 1000000LL + task.dur[v]; break;
            case 1: key[v] = (ll)task.dur[v] * 1000000LL + task.crit[v]; break;
            case 2: key[v] = -v; break;
            case 3: key[v] = (ll)task.succ[v].size() * 1000000000LL + (ll)task.crit[v] * 1000000LL + task.dur[v]; break;
            case 4: key[v] = -(ll)task.crit[v] * 1000000LL - task.dur[v]; break;
            case 5: key[v] = (ll)task.inSum[v] * 1000000LL - (ll)task.outSum[v]; break;
            case 6: key[v] = -(ll)task.dur[v] * 1000000LL - task.crit[v]; break;
            case 7: key[v] = (ll)task.outSum[v] * 1000000LL + task.crit[v]; break;
            default: key[v] = v; break; // adaptive READY_MODE=2: larger node first
        }
    }
    using Ready = pair<ll, int>;
    priority_queue<Ready, vector<Ready>, greater<Ready>> ready;
    for (int v = 0; v < task.n; ++v) if (indeg[v] == 0) ready.push({-key[v], v});
    using Run = pair<int, int>;
    priority_queue<Run, vector<Run>, greater<Run>> running;
    int time = 0, done = 0, runningCount = 0;
    while (done < task.n) {
        while (!running.empty() && running.top().first == time) {
            auto [f, v] = running.top(); running.pop();
            (void)f;
            --runningCount; ++done;
            for (int w : task.succ[v]) if (--indeg[w] == 0) ready.push({-key[w], w});
        }
        while (!ready.empty() && runningCount < B) {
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
    vector<tuple<int, int, int>> starts;
    starts.reserve(task.n);
    for (int v = 0; v < task.n; ++v) starts.push_back({plan.start[v], -v, v});
    sort(starts.begin(), starts.end());
    for (const auto &[tm, negv, v] : starts) {
        (void)negv;
        if (plan.batches.empty() || plan.batches.back().time != tm) plan.batches.push_back({tm, {}});
        plan.batches.back().nodes.push_back(v);
    }
    for (Batch &batch : plan.batches) sort(batch.nodes.begin(), batch.nodes.end(), greater<int>());
    vector<pair<int, Event>> raw;
    raw.reserve(2 * (task.edges.size() + task.n));
    for (const Edge &e : task.edges) {
        raw.push_back({plan.start[e.u], {e.size, 0, 0}});
        raw.push_back({plan.start[e.v] + task.dur[e.v], {0, e.size, 0}});
    }
    for (int v = 0; v < task.n; ++v) {
        raw.push_back({plan.start[v], {0, 0, 1}});
        raw.push_back({plan.start[v] + task.dur[v], {0, 0, -1}});
    }
    sort(raw.begin(), raw.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
    vector<pair<int, Event>> events;
    for (const auto &[tm, ev] : raw) {
        if (events.empty() || events.back().first != tm) events.push_back({tm, ev});
        else {
            Event &dst = events.back().second;
            dst.pos += ev.pos; dst.neg += ev.neg; dst.dc += ev.dc;
        }
    }
    ll mem = 0;
    int conc = 0;
    for (const auto &[tm, ev] : events) {
        (void)tm;
        mem += ev.pos;
        plan.peak = max(plan.peak, mem);
        conc += ev.dc;
        plan.peakConc = max(plan.peakConc, conc);
        mem -= ev.neg;
        plan.peak = max(plan.peak, mem);
    }
    return plan;
}

static void ensurePlans(Task &task) {
    if (task.planned) return;
    bool dense = task.n >= 200 || task.m >= 600;
    if (dense) {
        task.plans.push_back(makePlan(task, 0));
        task.plans.push_back(makePlan(task, 2));
        task.plans.push_back(makePlan(task, 8));
    } else {
        for (int v = 0; v < 9; ++v) task.plans.push_back(makePlan(task, v));
    }
    task.peak = task.plans[0].peak;
    ll bestDuration = task.plans[0].duration;
    for (const Plan &p : task.plans) {
        if (p.peak < task.peak || (p.peak == task.peak && p.duration < bestDuration)) {
            task.peak = p.peak;
            bestDuration = p.duration;
        }
    }
    task.planned = true;
}

static bool bankerSafe(int g, ll extraReservation = -1, ll extraClaim = -1) {
    vector<pair<ll, ll>> order; // (remaining need, allocation)
    order.reserve(active.size() + 1);
    ll used = 0;
    for (const ActiveTask &a : active) if (a.gpu == g) {
        const Task &task = tasks[a.tid];
        ll allocation = task.reserved;
        ll need = max(0LL, task.totalTensor - allocation);
        order.push_back({need, allocation});
        used += allocation;
    }
    if (extraReservation >= 0) {
        order.push_back({max(0LL, extraClaim - extraReservation), extraReservation});
        used += extraReservation;
    }
    ll available = gpus[g].cap - used;
    if (available < 0) return false;
    sort(order.begin(), order.end());
    for (const auto &[need, allocation] : order) {
        if (need > available) return false;
        available += allocation;
    }
    return true;
}

static ll taskPeak(const Task &task) {
    return task.peak;
}

static int chooseGPU(const Task &task) {
    vector<pair<ll, int>> options;
    options.reserve(K);
    for (int g = 0; g < K; ++g) {
        if (task.peak > gpus[g].cap) continue;
        ll work = gpus[g].remainingWork + task.sumDur;
        ll steps = (work + B - 1) / B;
        ll score = steps * 1000000LL + gpus[g].reserved * 1000LL / max(1LL, gpus[g].cap) - g;
        options.push_back({score, g});
    }
    sort(options.begin(), options.end());
    for (const auto &[score, g] : options) {
        (void)score;
        if (bankerSafe(g, task.peak, task.totalTensor)) return g;
    }
    return -1;
}

static void admitTasks(int currentT) {
    (void)currentT;
    for (int id : waiting) ensurePlans(tasks[id]);
    sort(waiting.begin(), waiting.end(), [&](int a, int b) {
        const Task &x = tasks[a], &y = tasks[b];
#if ADMIT_SORT == 0
        if (x.sumDur != y.sumDur) return x.sumDur < y.sumDur;
#elif ADMIT_SORT == 1
        if (x.peak != y.peak) return x.peak < y.peak;
        if (x.sumDur != y.sumDur) return x.sumDur < y.sumDur;
#else
        if (x.totalTensor != y.totalTensor) return x.totalTensor < y.totalTensor;
#endif
        return x.id < y.id;
    });
    vector<int> still;
    for (int id : waiting) {
        Task &task = tasks[id];
        int g = chooseGPU(task);
        if (g < 0) {
            still.push_back(id);
            continue;
        }
        task.gpu = g;
        task.reserved = task.peak;
        task.liveMem = 0;
        task.releasedNow = 0;
        task.runningNodes = 0;
        task.doneNodes = 0;
        task.admitted = true;
        gpus[g].reserved += task.reserved;
        gpus[g].remainingWork += task.sumDur;
        active.push_back({task.id, g});
        for (int v = 0; v < task.n; ++v) if (task.pred[v].empty()) {
            task.state[v] = 1;
            gpus[g].ready.push({task.id, v});
        }
    }
    waiting.swap(still);
}

static void processCompletions(int t) {
    int finishTime = t + 1;
    fill(releasedAtLaunch.begin(), releasedAtLaunch.end(), 0);
    for (const ActiveTask &a : active) tasks[a.tid].releasedNow = 0;
    while (!runningEvents.empty() && get<0>(runningEvents.top()) == finishTime) {
        auto [f, g, tid, v] = runningEvents.top();
        runningEvents.pop();
        (void)f;
        Task &task = tasks[tid];
        task.state[v] = 3;
        ++task.doneNodes;
        --gpus[g].running;
        --task.runningNodes;
        gpus[g].actualMem -= task.inSum[v];
        task.liveMem -= task.inSum[v];
        task.releasedNow += task.inSum[v];
        releasedAtLaunch[g] += task.inSum[v];
        for (int w : task.succ[v]) if (task.state[w] == 0) {
            bool allDone = true;
            for (int p : task.pred[w]) if (task.state[p] != 3) { allDone = false; break; }
            if (allDone) {
                task.state[w] = 1;
                gpus[g].ready.push({tid, w});
            }
        }
    }
}

static void releaseCompletedReservations() {
    size_t kept = 0;
    for (size_t i = 0; i < active.size(); ++i) {
        ActiveTask a = active[i];
        Task &task = tasks[a.tid];
        ll newReserved = max(0LL, task.liveMem);
        gpus[a.gpu].reserved -= task.reserved - newReserved;
        task.reserved = newReserved;
        task.releasedNow = 0;
        if (task.doneNodes == task.n) {
            gpus[a.gpu].reserved -= task.reserved;
            task.reserved = 0;
            task.admitted = false;
        } else {
            if (kept != i) active[kept] = a;
            ++kept;
        }
    }
    active.resize(kept);
    fill(releasedAtLaunch.begin(), releasedAtLaunch.end(), 0);
}

static vector<array<int, 4>> launchReady(int t) {
    vector<array<int, 4>> out;
    int launchTime = t + 1;
    for (int g = 0; g < K; ++g) {
        vector<pair<int, int>> deferred;
        while (!gpus[g].ready.empty() && gpus[g].running < B) {
            auto [tid, v] = gpus[g].ready.top();
            gpus[g].ready.pop();
            Task &task = tasks[tid];
            if (task.state[v] != 1) continue;
            ll extra = task.outSum[v];
            ll required = task.liveMem + task.releasedNow + extra;
            ll delta = max(0LL, required - task.reserved);
            ll available = gpus[g].cap - gpus[g].reserved;
            ll need = max(0LL, task.totalTensor - task.reserved);
            if (delta > 0 && (delta > need || need > available)) {
                deferred.push_back({tid, v});
                continue;
            }
            if (gpus[g].actualMem + releasedAtLaunch[g] + extra > gpus[g].cap) {
                deferred.push_back({tid, v});
                continue;
            }
            if (delta > 0) {
                task.reserved += delta;
                gpus[g].reserved += delta;
            }
            task.state[v] = 2;
            ++gpus[g].running;
            ++task.runningNodes;
            gpus[g].remainingWork -= task.dur[v];
            gpus[g].actualMem += extra;
            task.liveMem += extra;
            out.push_back({task.id, v + 1, launchTime, g + 1});
            runningEvents.push({launchTime + task.dur[v], g, task.id, v});
        }
        for (const auto &item : deferred) gpus[g].ready.push(item);
    }
    scheduled += out.size();
    return out;
}

static ll nextEvent(int sim) {
    ll next = INF;
    if (!runningEvents.empty()) next = (ll)get<0>(runningEvents.top()) - 1;
    if (next == INF || next <= sim) next = sim + 1;
    return next;
}

static vector<array<int, 4>> fastForward(int startT) {
    vector<array<int, 4>> all;
    int sim = startT;
    ll iterations = 0;
    while (scheduled < totalKernels) {
        if (++iterations > totalKernels * 4 + 1000) break;
        processCompletions(sim);
        admitTasks(sim);
        auto decisions = launchReady(sim);
        releaseCompletedReservations();
        all.insert(all.end(), decisions.begin(), decisions.end());
        if (scheduled >= totalKernels) break;
        sim = (int)nextEvent(sim);
    }
    return all;
}

static void emit(const vector<array<int, 4>> &decisions) {
    cout << decisions.size() << '\n';
    for (const auto &d : decisions) cout << d[0] << ' ' << d[1] << ' ' << d[2] << ' ' << d[3] << '\n';
    cout.flush();
}

int adaptive_main(int N, int K_, int B_) {
    K = K_; B = B_;
    capacities.resize(K);
    gpus.resize(K);
    releasedAtLaunch.assign(K, 0);
    for (int g = 0; g < K; ++g) {
        in >> capacities[g];
        gpus[g].cap = capacities[g];
    }
    int arrived = 0;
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
            int id = task.id;
            tasks[id] = std::move(task);
            waiting.push_back(id);
            ++arrived;
            totalKernels += tasks[id].n;
        }
        if (arrived == N) {
            emit(fastForward(t));
            break;
        }
        processCompletions(t);
        admitTasks(t);
        auto decisions = launchReady(t);
        releaseCompletedReservations();
        emit(decisions);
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
    for (int g = 0; g < K; ++g) { cin >> capacities[g]; gpus[g].cap = capacities[g]; }

    vector<Task> pending;
    vector<Candidate> candidates;
    vector<Commit> committed;
    int arrived = 0;
    size_t pendingNodes = 0;
    bool dirty = true;
    bool fastMode = false;
    double cpuStart = (double)clock() / CLOCKS_PER_SEC;
    while (true) {
        int t, incoming;
        if (!(cin >> t >> incoming)) break;
        size_t oldPendingCount = pending.size();
        if (incoming > 0) {
            for (int j = 0; j < incoming; ++j) {
                Task task;
                cin >> task.id >> task.n >> task.m;
                task.arrival = t;
                task.dur.resize(task.n);
                for (int &x : task.dur) cin >> x;
                task.edges.resize(task.m);
                task.pred.assign(task.n, {}); task.succ.assign(task.n, {});
                for (Edge &e : task.edges) {
                    cin >> e.u >> e.v >> e.size; --e.u; --e.v;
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

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int N, K, B;
    if (!(cin >> N >> K >> B)) return 0;
    if (K == 1 && (B == 2 || B == 3)) return adaptive::adaptive_main(N, K, B);
    if (N <= 50) return rolling::rolling_main(N, K, B);
    if (N <= 100 && B >= 16) return rolling::rolling_main(N, K, B);
    if (N <= 200 && B >= 64) return rolling::rolling_main(N, K, B);
    return adaptive::adaptive_main(N, K, B);
}

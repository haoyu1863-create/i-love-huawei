#include <bits/stdc++.h>
using namespace std;

#define READY_MODE 2
#define ADMIT_MODE 1
#define SORT_MODE 6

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
    task.crit.assign(task.n, 0);
    for (int v = task.n - 1; v >= 0; --v) {
        int best = 0;
        for (int w : task.succ[v]) best = max(best, task.crit[w]);
        task.crit[v] = task.dur[v] + best;
    }
}

static int chooseGPU(const Task &task, int mode) {
    int best = -1;
    ll bestScore = LLONG_MAX;
    for (int g = 0; g < K; ++g) {
        if (gpus[g].cap - gpus[g].reserved < task.totalTensor) continue;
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
    sort(waiting.begin(), waiting.end(), [&](int a, int b) {
        const Task &x = tasks[a], &y = tasks[b];
        ll wx = 0, wy = 0;
        for (int d : x.dur) wx += d;
        for (int d : y.dur) wy += d;
#if SORT_MODE == 0
        if (x.totalTensor != y.totalTensor) return x.totalTensor < y.totalTensor;
#elif SORT_MODE == 1
        if (x.totalTensor != y.totalTensor) return x.totalTensor > y.totalTensor;
#elif SORT_MODE == 2
        if (x.crit[0] != y.crit[0]) return x.crit[0] > y.crit[0];
#elif SORT_MODE == 3
        if (wx != wy) return wx > wy;
#elif SORT_MODE == 4
        if (x.arrival != y.arrival) return x.arrival < y.arrival;
#elif SORT_MODE == 5
        if (x.totalTensor != y.totalTensor) return x.totalTensor < y.totalTensor;
        if (x.crit[0] != y.crit[0]) return x.crit[0] > y.crit[0];
#elif SORT_MODE == 6
        if (wx != wy) return wx < wy;
#endif
        return x.id < y.id;
    });
    vector<int> still;
    for (int id : waiting) {
        Task &task = tasks[id];
        int g = chooseGPU(task, mode);
        if (g < 0) {
            still.push_back(id);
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
        admitTasks(sim, mode);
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
    int admissionMode = ADMIT_MODE;
    while (true) {
        int t, incoming;
        if (!(cin >> t >> incoming)) break;
        for (int j = 0; j < incoming; ++j) {
            Task task;
            cin >> task.id >> task.n >> task.m;
            task.arrival = t;
            task.dur.resize(task.n);
            for (int &x : task.dur) cin >> x;
            task.edges.resize(task.m);
            for (Edge &e : task.edges) {
                cin >> e.u >> e.v >> e.size;
                --e.u; --e.v;
            }
            prepareTask(task);
            int taskId = task.id;
            tasks[taskId] = std::move(task);
            waiting.push_back(taskId);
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
        admitTasks(t, admissionMode);
        auto decisions = launchReady(t);
        applyReleases(releases);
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
};

struct Event {
    ll pos = 0, neg = 0;
    int conc = 0;
    bool empty() const { return pos == 0 && neg == 0 && conc == 0; }
};

struct GPU {
    ll cap = 0;
    map<ll, Event> events;
};

struct Plan {
    vector<int> start;
    ll duration = 0, peak = 0, peakConc = 0;
    map<ll, Event> events;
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
    for (const Edge &e : task.edges) {
        plan.events[plan.start[e.u]].pos += e.size;
        plan.events[plan.start[e.v] + task.dur[e.v]].neg += e.size;
    }
    for (int v = 0; v < task.n; ++v) {
        ++plan.events[plan.start[v]].conc;
        --plan.events[plan.start[v] + task.dur[v]].conc;
    }
    ll mem = 0; int conc = 0;
    for (auto &[tm, ev] : plan.events) {
        mem += ev.pos; conc += ev.conc;
        plan.peak = max(plan.peak, mem);
        plan.peakConc = max(plan.peakConc, (ll)conc);
        mem -= ev.neg;
        plan.peak = max(plan.peak, mem);
    }
    for (auto it = plan.events.begin(); it != plan.events.end();) {
        if (it->second.empty()) it = plan.events.erase(it); else ++it;
    }
    return plan;
}

static bool profileFits(const GPU &gpu, const Plan &plan, ll begin, ll &jump) {
    ll end = begin + plan.duration;
    ll mem = 0; int conc = 0;
    auto before = gpu.events.begin();
    while (before != gpu.events.end() && before->first < begin) {
        mem += before->second.pos - before->second.neg;
        conc += before->second.conc;
        ++before;
    }
    auto gi = gpu.events.lower_bound(begin);
    auto pi = plan.events.begin();
    bool bad = false;
    while ((gi != gpu.events.end() && gi->first <= end) ||
           (pi != plan.events.end() && pi->first <= plan.duration)) {
        ll tm = INF;
        if (gi != gpu.events.end() && gi->first <= end) tm = min(tm, gi->first);
        if (pi != plan.events.end() && pi->first <= plan.duration) tm = min(tm, begin + pi->first);
        if (tm == INF) break;
        ll pos = 0, neg = 0; int dc = 0;
        if (gi != gpu.events.end() && gi->first == tm) {
            pos += gi->second.pos; neg += gi->second.neg; dc += gi->second.conc; ++gi;
        }
        if (pi != plan.events.end() && begin + pi->first == tm) {
            pos += pi->second.pos; neg += pi->second.neg; dc += pi->second.conc; ++pi;
        }
        mem += pos; conc += dc;
        if (mem < 0 || conc < 0 || mem > gpu.cap || conc > B) bad = true;
        mem -= neg;
        if (mem < 0 || conc < 0 || mem > gpu.cap || conc > B) bad = true;
        if (bad && mem >= 0 && conc >= 0 && mem <= gpu.cap && conc <= B) {
            jump = tm + 1; return false;
        }
    }
    if (bad) { jump = end + 1; return false; }
    jump = begin + 1; return true;
}

static ll earliestProfileFit(const GPU &gpu, const Plan &plan, ll minBegin) {
    if (plan.peak > gpu.cap || plan.peakConc > B) return INF;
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
    vector<Plan> plans;
    for (int v = 0; v < 8; ++v) plans.push_back(makePlan(task, v));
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
                best.begin = begin; best.gpu = g; best.variant = v; best.plan = plan;
            }
        }
    }
    return best;
}

static void addPlanToCalendars(const Candidate &cand) {
    GPU &gpu = gpus[cand.gpu];
    for (const auto &[rt, ev] : cand.plan.events) {
        Event &dst = gpu.events[cand.begin + rt];
        dst.pos += ev.pos; dst.neg += ev.neg; dst.conc += ev.conc;
    }
    for (auto it = gpu.events.begin(); it != gpu.events.end();) {
        if (it->second.empty()) it = gpu.events.erase(it); else ++it;
    }
}

static void rebuildCalendars(const vector<Commit> &committed) {
    for (auto &gpu : gpus) gpu.events.clear();
    for (const auto &c : committed) addPlanToCalendars(c.cand);
}

static void replan(vector<Task> &pending, vector<Candidate> &candidates, const vector<Commit> &committed, int currentT) {
    rebuildCalendars(committed);
    ll savedMakespan = globalMakespan, savedMaxFirst = globalMaxFirst;
    sort(pending.begin(), pending.end(), [](const Task &a, const Task &b) {
        ll sa = 0, sb = 0;
        for (auto &e : a.edges) sa += e.size;
        for (auto &e : b.edges) sb += e.size;
        if (sa != sb) return sa < sb;
        return a.id < b.id;
    });
    candidates.assign(pending.size(), Candidate());
    for (int i = 0; i < (int)pending.size(); ++i) {
        Candidate best = evaluateTask(pending[i], currentT);
        if (!best.ok) {
            best.plan = makePlan(pending[i], 0);
            ll last = currentT;
            for (int g = 0; g < K; ++g) if (best.plan.peak <= gpus[g].cap && best.plan.peakConc <= B) {
                best.gpu = g;
                if (!gpus[g].events.empty()) last = max(last, gpus[g].events.rbegin()->first);
                break;
            }
            best.begin = max(last + 1, (ll)currentT + 1);
            best.completion = best.begin + best.plan.duration - 1;
            best.first = best.begin - pending[i].arrival;
        }
        candidates[i] = best;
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
    bool dirty = true;
    while (true) {
        int t, incoming;
        if (!(cin >> t >> incoming)) break;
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
                pending.push_back(std::move(task));
                ++arrived;
            }
            dirty = true;
        }
        if (dirty) {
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
        vector<Task> nextPending;
        vector<Candidate> nextCandidates;
        for (int i = 0; i < (int)pending.size(); ++i) {
            if (candidates[i].begin <= t + 1) {
                const Task &task = pending[i];
                const Candidate &cand = candidates[i];
                for (int v = 0; v < task.n; ++v) decisions.push_back({task.id, v + 1, (int)(cand.begin + cand.plan.start[v]), cand.gpu + 1});
                committed.push_back({task.id, task.n, cand});
                globalMakespan = max(globalMakespan, cand.completion);
                globalMaxFirst = max(globalMaxFirst, cand.first);
                dirty = true;
            } else {
                nextPending.push_back(std::move(pending[i]));
                nextCandidates.push_back(candidates[i]);
            }
        }
        pending.swap(nextPending);
        candidates.swap(nextCandidates);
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
    if (N > 200) return adaptive::adaptive_main(N, K, B);
    if (K == 2 && (B == 2 || B == 3)) return adaptive::adaptive_main(N, K, B);
    if (N <= 6) return rolling::rolling_main(N, K, B);
    if (N <= 10 && B >= 2) return rolling::rolling_main(N, K, B);
    if (N <= 12 && B >= 3) return rolling::rolling_main(N, K, B);
    if (N <= 20 && B >= 16) return rolling::rolling_main(N, K, B);
    return adaptive::adaptive_main(N, K, B);
}

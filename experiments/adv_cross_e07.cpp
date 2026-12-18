#include <bits/stdc++.h>
using namespace std;

using ll = long long;
static constexpr ll INF = (1LL << 60);

namespace adv_cross {

struct Edge {
    int u, v, size;
};

struct Task {
    int id = 0, n = 0, arrival = 0;
    vector<int> dur;
    vector<Edge> edges;
    vector<vector<int>> inEdges, outEdges, pred, succ;
    vector<int> edgeGpu;
    vector<int> state;
    vector<int> left;
    vector<ll> crit, descWork, inSum, outSum;
    ll totalTensor = 0, totalDur = 0, maxNeed = 0;
    bool started = false;
    bool active = false;
    int home = -1;
    int leftNodes = 0;
    vector<char> allowed;
    vector<ll> workOnGpu;
};

struct ReadyItem {
    ll crit = 0, descWork = 0, totalDur = 0;
    int dur = 0, arrival = 0, tid = 0, v = 0;
    ll seq = 0;
    bool boost = false;
};

static int readyPolicy = 0;
static int gpuPolicy = 0;
static int admitPolicy = 0;
static int homePolicy = 0;

static bool higherPriority(const ReadyItem &a, const ReadyItem &b) {
    auto tieTask = [](const ReadyItem &x, const ReadyItem &y) {
        if (x.arrival != y.arrival) return x.arrival < y.arrival;
        if (x.tid != y.tid) return x.tid < y.tid;
        return x.v < y.v;
    };
    switch (readyPolicy) {
        case 1: // Shortest whole task first.
            if (a.totalDur != b.totalDur) return a.totalDur < b.totalDur;
            if (a.crit != b.crit) return a.crit > b.crit;
            break;
        case 2: // Smallest remaining descendant work first.
            if (a.descWork != b.descWork) return a.descWork < b.descWork;
            if (a.crit != b.crit) return a.crit > b.crit;
            break;
        case 3: // Shortest kernel first.
            if (a.dur != b.dur) return a.dur < b.dur;
            if (a.crit != b.crit) return a.crit > b.crit;
            break;
        case 4: // Critical path, then oldest task.
            if (a.crit != b.crit) return a.crit > b.crit;
            if (a.arrival != b.arrival) return a.arrival < b.arrival;
            break;
        case 5: // Start every task promptly, then critical path.
            if (a.boost != b.boost) return a.boost > b.boost;
            if (a.crit != b.crit) return a.crit > b.crit;
            break;
        case 6: // Short task, then oldest arrival.
            if (a.totalDur != b.totalDur) return a.totalDur < b.totalDur;
            if (a.arrival != b.arrival) return a.arrival < b.arrival;
            if (a.crit != b.crit) return a.crit > b.crit;
            break;
        case 7: // FIFO ready order, matching the published queue discipline.
            if (a.seq != b.seq) return a.seq < b.seq;
            break;
        case 8: // Task order, then FIFO within a task.
            if (a.tid != b.tid) return a.tid < b.tid;
            if (a.seq != b.seq) return a.seq < b.seq;
            break;
        case 9: // Shortest remaining critical path first.
            if (a.crit != b.crit) return a.crit < b.crit;
            if (a.dur != b.dur) return a.dur < b.dur;
            break;
        case 10: // Short critical path, then short whole task.
            if (a.crit != b.crit) return a.crit < b.crit;
            if (a.totalDur != b.totalDur) return a.totalDur < b.totalDur;
            break;
        default: // Critical path, then short kernels/tasks.
            if (a.crit != b.crit) return a.crit > b.crit;
            if (a.dur != b.dur) return a.dur < b.dur;
            if (a.totalDur != b.totalDur) return a.totalDur < b.totalDur;
            break;
    }
    return tieTask(a, b);
}

struct ReadyCmp {
    bool operator()(const ReadyItem &a, const ReadyItem &b) const {
        return higherPriority(b, a);
    }
};

struct GPU {
    ll cap = 0;
    ll mem = 0;          // Memory after releases at the last processed time.
    ll runningWork = 0;  // Full durations of currently running kernels.
    ll remainingWork = 0; // Admitted work not launched yet.
    ll totalWork = 0;    // Cumulative work, used to break idle-GPU ties.
    ll reserved = 0;     // Sum of whole-task guarantees on this GPU.
    ll expansionUsed = 0; // Actual memory used by tasks homed elsewhere.
    int running = 0;
};

struct Completion {
    ll finish;
    int tid, v, gpu;
    bool operator>(const Completion &other) const {
        if (finish != other.finish) return finish > other.finish;
        if (tid != other.tid) return tid > other.tid;
        return v > other.v;
    }
};

struct Release {
    ll time;
    int gpu;
    ll size;
    bool expansion = false;
    bool operator>(const Release &other) const {
        if (time != other.time) return time > other.time;
        if (gpu != other.gpu) return gpu > other.gpu;
        return size > other.size;
    }
};

struct Decision {
    int tid, v, gpu;
    ll start;
};

class Scheduler {
public:
    int N = 0, K = 0, B = 0;
    vector<ll> caps;
    vector<Task> tasks;
    vector<GPU> gpus;
    priority_queue<Completion, vector<Completion>, greater<Completion>> completions;
    priority_queue<Release, vector<Release>, greater<Release>> releases;
    priority_queue<ReadyItem, vector<ReadyItem>, ReadyCmp> ready;
    vector<int> waiting;
    bool waitingDirty = false;
    ll readySeq = 0;
    ll scheduled = 0, totalKernels = 0, totalDur = 0;
    ll finalArrival = -1, tmax = -1;

    void init(int n, int k, int b, const vector<ll> &capacities) {
        N = n; K = k; B = b;
        caps = capacities;
        tasks.resize(N + 1);
        gpus.resize(K);
        for (int g = 0; g < K; ++g) gpus[g].cap = caps[g];
    }

    void addTask(int id, int arrival, vector<int> durations, vector<Edge> edges) {
        Task t;
        t.id = id;
        t.n = static_cast<int>(durations.size());
        t.arrival = arrival;
        t.dur = std::move(durations);
        t.edges = std::move(edges);
        t.inEdges.resize(t.n);
        t.outEdges.resize(t.n);
        t.pred.resize(t.n);
        t.succ.resize(t.n);
        t.edgeGpu.resize(t.edges.size(), -1);
        t.state.assign(t.n, 0);
        t.left.resize(t.n, 0);
        t.allowed.assign(K, 0);
        t.workOnGpu.assign(K, 0);
        t.leftNodes = t.n;
        t.crit.resize(t.n, 0);
        t.descWork.resize(t.n, 0);
        t.inSum.assign(t.n, 0);
        t.outSum.assign(t.n, 0);
        for (int i = 0; i < static_cast<int>(t.edges.size()); ++i) {
            const Edge &e = t.edges[i];
            t.inEdges[e.v].push_back(i);
            t.outEdges[e.u].push_back(i);
            t.pred[e.v].push_back(e.u);
            t.succ[e.u].push_back(e.v);
            ++t.left[e.v];
            t.inSum[e.v] += e.size;
            t.outSum[e.u] += e.size;
            t.totalTensor += e.size;
        }
        for (int d : t.dur) t.totalDur += d;
        for (int v = 0; v < t.n; ++v)
            t.maxNeed = max(t.maxNeed, t.inSum[v] + t.outSum[v]);
        for (int v = t.n - 1; v >= 0; --v) {
            ll best = 0, work = 0;
            for (int w : t.succ[v]) {
                best = max(best, t.crit[w]);
                work += t.descWork[w];
            }
            t.crit[v] = t.dur[v] + best;
            t.descWork[v] = t.dur[v] + work;
        }
        tasks[id] = std::move(t);
        totalKernels += tasks[id].n;
        totalDur += tasks[id].totalDur;
        finalArrival = max(finalArrival, static_cast<ll>(arrival));
        waiting.push_back(id);
        waitingDirty = true;
    }

    void finishInput() {
        tmax = finalArrival + totalDur;
    }

    vector<Decision> step(ll start) {
        vector<Decision> out;
        processCompletions(start);
        applyReleasesBefore(start);
        admitTasks();

        vector<ReadyItem> deferred;
        while (!ready.empty()) {
            ReadyItem item = ready.top();
            ready.pop();
            Task &t = tasks[item.tid];
            if (t.state[item.v] != 1) continue;
            int gpu = chooseGPU(t, item.v);
            if (gpu < 0) {
                deferred.push_back(item);
                continue;
            }
            launch(item, gpu, start, out);
        }
        for (const ReadyItem &item : deferred) ready.push(item);
        applyReleasesAt(start);
        return out;
    }

    vector<Decision> fastForward(ll after) {
        vector<Decision> all;
        ll lastStart = after;
        bool retryNext = hadReleaseAtLastStep;
        while (scheduled < totalKernels) {
            ll start;
            if (retryNext) {
                start = lastStart + 1;
            } else {
                ll event = earliestEvent();
                if (event == INF) start = lastStart + 1;
                else start = max(lastStart + 1, event);
            }
            if (start > tmax) break;
            vector<Decision> batch = step(start);
            all.insert(all.end(), batch.begin(), batch.end());
            retryNext = hadReleaseAtLastStep;
            lastStart = start;
        }
        return all;
    }

private:
    bool hadReleaseAtLastStep = false;

    void pushReady(int tid, int v) {
        const Task &t = tasks[tid];
        ready.push({t.crit[v], t.descWork[v], t.totalDur, t.dur[v],
                    t.arrival, tid, v, readySeq++, t.inEdges[v].empty() && !t.started});
    }

    void processCompletions(ll start) {
        while (!completions.empty() && completions.top().finish <= start) {
            Completion c = completions.top();
            completions.pop();
            Task &t = tasks[c.tid];
            if (t.state[c.v] != 2) continue;
            t.state[c.v] = 3;
            --gpus[c.gpu].running;
            gpus[c.gpu].runningWork -= t.dur[c.v];
            for (int ei : t.outEdges[c.v]) {
                int w = t.edges[ei].v;
                if (--t.left[w] == 0 && t.state[w] == 0) {
                    t.state[w] = 1;
                    pushReady(c.tid, w);
                }
            }
            if (--t.leftNodes == 0) {
                for (int g = 0; g < K; ++g) {
                    if (t.allowed[g]) {
                        if (t.home == g) gpus[g].reserved -= t.totalTensor;
                        gpus[g].remainingWork -= t.totalDur - t.workOnGpu[g];
                    }
                }
                t.active = false;
                waitingDirty = true;
            }
        }
    }

    void applyReleasesBefore(ll start) {
        while (!releases.empty() && releases.top().time < start) {
            Release r = releases.top();
            releases.pop();
            gpus[r.gpu].mem -= r.size;
            if (r.expansion) {
                gpus[r.gpu].expansionUsed -= r.size;
                waitingDirty = true;
            }
        }
    }

    bool applyReleasesAt(ll start) {
        bool any = false;
        while (!releases.empty() && releases.top().time == start) {
            Release r = releases.top();
            releases.pop();
            gpus[r.gpu].mem -= r.size;
            if (r.expansion) {
                gpus[r.gpu].expansionUsed -= r.size;
                waitingDirty = true;
            }
            any = true;
        }
        hadReleaseAtLastStep = any;
        return any;
    }

    ll earliestEvent() const {
        ll e = INF;
        if (!completions.empty()) e = min(e, completions.top().finish);
        if (!releases.empty()) e = min(e, releases.top().time);
        return e;
    }

    void admitTasks() {
        if (!waitingDirty) return;
        sort(waiting.begin(), waiting.end(), [&](int a, int b) {
            const Task &x = tasks[a], &y = tasks[b];
            if (admitPolicy == 1 || admitPolicy == 3) {
                if (x.totalDur != y.totalDur) return x.totalDur < y.totalDur;
                if (x.totalTensor != y.totalTensor) return x.totalTensor < y.totalTensor;
            } else if (admitPolicy == 4) {
                if (x.totalTensor != y.totalTensor) return x.totalTensor > y.totalTensor;
                if (x.totalDur != y.totalDur) return x.totalDur < y.totalDur;
            } else if (admitPolicy == 5) {
                if (x.totalDur != y.totalDur) return x.totalDur > y.totalDur;
                if (x.totalTensor != y.totalTensor) return x.totalTensor > y.totalTensor;
            } else if (admitPolicy == 6) {
                ll cx = *max_element(x.crit.begin(), x.crit.end());
                ll cy = *max_element(y.crit.begin(), y.crit.end());
                if (cx != cy) return cx > cy;
                if (x.totalDur != y.totalDur) return x.totalDur < y.totalDur;
            } else {
                if (x.totalTensor != y.totalTensor) return x.totalTensor < y.totalTensor;
                if (admitPolicy == 2 && x.totalDur != y.totalDur)
                    return x.totalDur < y.totalDur;
            }
            return x.id < y.id;
        });
        vector<int> still;
        for (int id : waiting) {
            Task &t = tasks[id];
            int gpu = chooseInitialGPU(t);
            if (gpu < 0) {
                still.push_back(id);
                continue;
            }
            t.active = true;
            t.home = gpu;
            t.allowed[gpu] = 1;
            gpus[gpu].reserved += t.totalTensor;
            gpus[gpu].remainingWork += t.totalDur;
            for (int v = 0; v < t.n; ++v) {
                if (t.inEdges[v].empty()) {
                    t.state[v] = 1;
                    pushReady(id, v);
                }
            }
        }
        waiting.swap(still);
        waitingDirty = false;
    }

    int chooseInitialGPU(const Task &t) const {
        int best = -1;
        ll bestTotal = INF, bestCap = INF, bestScore = INF;
        for (int g = 0; g < K; ++g) {
            const GPU &gpu = gpus[g];
            if (gpu.reserved + gpu.expansionUsed + t.totalTensor > gpu.cap) continue;
            ll score = 0;
            if (homePolicy == 3 || homePolicy == 4) {
                ll work = gpu.remainingWork + t.totalDur;
                ll steps = (work + B - 1) / B;
                ll pressure = gpu.reserved * 1000 / max(1LL, gpu.cap);
                score = steps * 1000000 + (homePolicy == 3 ? -pressure : pressure) - g;
            }
            bool better = false;
            if (best < 0) better = true;
            else if (homePolicy == 3 || homePolicy == 4) {
                if (score != bestScore) better = score < bestScore;
                else if (gpu.cap != bestCap) better = gpu.cap < bestCap;
            } else if (homePolicy == 1) {
                if (gpu.cap != bestCap) better = gpu.cap < bestCap;
                else better = gpu.totalWork < bestTotal;
            } else if (homePolicy == 2) {
                if (gpu.totalWork != bestTotal) better = gpu.totalWork < bestTotal;
                else if (gpu.mem != gpus[best].mem) better = gpu.mem < gpus[best].mem;
                else better = gpu.cap < bestCap;
            } else {
                if (gpu.totalWork != bestTotal) better = gpu.totalWork < bestTotal;
                else if (gpu.cap != bestCap) better = gpu.cap < bestCap;
            }
            if (better) {
                best = g;
                bestTotal = gpu.totalWork;
                bestCap = gpu.cap;
                bestScore = score;
            }
        }
        return best;
    }

    int chooseGPU(Task &t, int v) {
        ll bestLoad = INF, bestCross = INF, bestTotal = INF, bestCap = INF;
        int best = -1;
        bool bestNeedsReservation = false;

        auto consider = [&](int g, bool needsReservation) {
            const GPU &gpu = gpus[g];
            if (gpu.running >= B) return;
            ll same = 0;
            for (int ei : t.inEdges[v]) {
                if (t.edgeGpu[ei] == g) same += t.edges[ei].size;
            }
            ll cross = t.inSum[v] - same;
            ll pos = t.outSum[v] + cross;
            if (gpu.mem + pos > gpu.cap) return;
            if (t.home != g && gpu.reserved + gpu.expansionUsed + pos > gpu.cap) return;
            ll load = gpu.runningWork + t.dur[v];
            ll total = gpu.totalWork;
            ll cap = gpu.cap;
            bool better = false;
            if (best < 0) better = true;
            else if (gpuPolicy == 1) {
                ll score = load * 1000 + cross;
                ll bestScore = bestLoad * 1000 + bestCross;
                if (score != bestScore) better = score < bestScore;
                else if (total != bestTotal) better = total < bestTotal;
                else if (cap != bestCap) better = cap < bestCap;
                else better = g < best;
            } else if (gpuPolicy == 2) {
                if (cross != bestCross) better = cross < bestCross;
                else if (load != bestLoad) better = load < bestLoad;
                else if (total != bestTotal) better = total < bestTotal;
                else if (cap != bestCap) better = cap < bestCap;
                else better = g < best;
            } else {
                if (load != bestLoad) better = load < bestLoad;
                else if (cross != bestCross) better = cross < bestCross;
                else if (total != bestTotal) better = total < bestTotal;
                else if (cap != bestCap) better = cap < bestCap;
                else better = g < best;
            }
            if (better) {
                best = g;
                bestLoad = load;
                bestCross = cross;
                bestTotal = total;
                bestCap = cap;
                bestNeedsReservation = needsReservation;
            }
        };

        for (int g = 0; g < K; ++g)
            if (t.allowed[g]) consider(g, false);

        if (gpuPolicy != 2 || best < 0) {
            for (int g = 0; g < K; ++g) {
                if (t.allowed[g]) continue;
                const GPU &gpu = gpus[g];
                ll load = gpu.runningWork + t.dur[v];
                if (best >= 0) {
                    if (gpuPolicy == 3) {
                        if (bestLoad <= 2 * t.dur[v]) continue;
                        if (gpu.reserved + gpu.expansionUsed + 2 * t.totalTensor > gpu.cap)
                            continue;
                    } else if (load >= bestLoad) {
                        continue;
                    }
                }
                consider(g, true);
            }
        }
        if (best >= 0 && bestNeedsReservation) {
            t.allowed[best] = 1;
            gpus[best].remainingWork += t.totalDur;
        }
        return best;
    }

    void launch(const ReadyItem &item, int gpu, ll start, vector<Decision> &out) {
        Task &t = tasks[item.tid];
        int v = item.v;
        ll finish = start + t.dur[v];
        ll pos = t.outSum[v];
        bool expansion = t.home != gpu;
        for (int ei : t.inEdges[v]) {
            const Edge &e = t.edges[ei];
            int producerGpu = t.edgeGpu[ei];
            if (producerGpu == gpu) {
                // Already allocated at producer start; release at consumer end.
                releases.push({finish, gpu, e.size, expansion});
            } else {
                // Destination copy is live during consumer execution.  The
                // source survives the consumer-start allocation step.
                pos += e.size;
                releases.push({finish, gpu, e.size, expansion});
                releases.push({start + 1, producerGpu, e.size, t.home != producerGpu});
            }
        }
        for (int ei : t.outEdges[v]) t.edgeGpu[ei] = gpu;
        t.state[v] = 2;
        t.started = true;
        GPU &g = gpus[gpu];
        g.mem += pos;
        if (expansion) g.expansionUsed += pos;
        ++g.running;
        g.runningWork += t.dur[v];
        g.remainingWork -= t.dur[v];
        g.totalWork += t.dur[v];
        t.workOnGpu[gpu] += t.dur[v];
        completions.push({finish, t.id, v, gpu});
        out.push_back({t.id, v + 1, gpu + 1, start});
        ++scheduled;
    }
};

static int envInt(const char *name, int fallback) {
    const char *value = getenv(name);
    return value ? atoi(value) : fallback;
}

} // namespace adv_cross

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    adv_cross::readyPolicy = adv_cross::envInt("ADV_CROSS_READY", 6);
    adv_cross::gpuPolicy = adv_cross::envInt("ADV_CROSS_GPU", 2);
    adv_cross::admitPolicy = adv_cross::envInt("ADV_CROSS_ADMIT", 1);
    adv_cross::homePolicy = adv_cross::envInt("ADV_CROSS_HOME", 1);

    int N, K, B;
    if (!(cin >> N >> K >> B)) return 0;
    vector<ll> caps(K);
    for (ll &cap : caps) cin >> cap;
    adv_cross::Scheduler scheduler;
    scheduler.init(N, K, B, caps);

    int arrived = 0;
    while (true) {
        ll now;
        int incoming;
        if (!(cin >> now >> incoming)) break;
        for (int j = 0; j < incoming; ++j) {
            int id, n, m;
            cin >> id >> n >> m;
            vector<int> dur(n);
            for (int &d : dur) cin >> d;
            vector<adv_cross::Edge> edges(m);
            for (adv_cross::Edge &e : edges) {
                cin >> e.u >> e.v >> e.size;
                --e.u; --e.v;
            }
            scheduler.addTask(id, static_cast<int>(now), std::move(dur), std::move(edges));
            ++arrived;
        }
        vector<adv_cross::Decision> decisions = scheduler.step(now + 1);
        if (arrived == N) {
            scheduler.finishInput();
            vector<adv_cross::Decision> future = scheduler.fastForward(now + 1);
            decisions.insert(decisions.end(), future.begin(), future.end());
            cout << decisions.size() << '\n';
            for (const auto &d : decisions)
                cout << d.tid << ' ' << d.v << ' ' << d.start << ' ' << d.gpu << '\n';
            cout.flush();
            return 0;
        }
        cout << decisions.size() << '\n';
        for (const auto &d : decisions)
            cout << d.tid << ' ' << d.v << ' ' << d.start << ' ' << d.gpu << '\n';
        cout.flush();
    }
    return 0;
}

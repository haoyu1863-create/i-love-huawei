#include <bits/stdc++.h>
using namespace std;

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

static Problem readProblem() {
    Problem p;
    int now = 0, incoming = 0;
    if (!(cin >> p.n >> p.k >> p.b)) return p;
    p.cap.resize(p.k);
    for (ll &x : p.cap) cin >> x;
    if (!(cin >> now >> incoming) || now != 0 || incoming != p.n) {
        throw runtime_error("offline_agent expects every task at time 0");
    }
    p.tasks.reserve(p.n);
    for (int ti = 0; ti < p.n; ++ti) {
        int id = 0, nv = 0, ne = 0;
        cin >> id >> nv >> ne;
        Task t;
        t.id = id;
        t.begin = (int)p.nodes.size();
        t.end = t.begin + nv;
        vector<int> dur(nv);
        for (int &x : dur) cin >> x;
        vector<Edge> localEdges(ne);
        for (Edge &e : localEdges) {
            cin >> e.u >> e.v >> e.size;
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

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    auto started = chrono::steady_clock::now();
    Problem p = readProblem();
    int total = (int)p.nodes.size();
    if (total == 0) {
        cout << 0 << '\n';
        return 0;
    }
    int budgetMs = min(800, max(1, envInt("OFFLINE_AGENT_BUDGET_MS", 700)));
    auto deadline = started + chrono::milliseconds(budgetMs);
    const ll lowerBound = scheduleLowerBound(p);
    Schedule best;
    bool haveBest = conservativeSchedule(p, best);
    if (total <= 6000 && chrono::steady_clock::now() < deadline) {
        if (baselineLikeSchedule(p, best)) haveBest = true;
    }

    int defaultAttempts;
    if (total <= 100) defaultAttempts = 320;
    else if (total <= 400) defaultAttempts = 220;
    else if (total <= 1500) defaultAttempts = 120;
    else if (total <= 6000) defaultAttempts = 48;
    else if (total <= 20000) defaultAttempts = 20;
    else defaultAttempts = 10;
    int attempts = max(0, envInt("OFFLINE_AGENT_ATTEMPTS", defaultAttempts));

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
    int rollingAttempts = max(0, envInt("ADV_BEAM_ROLLING_ITERS", 10000));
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

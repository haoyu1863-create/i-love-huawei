from pathlib import Path

base = Path('roll_opt_v1.cpp').read_text(encoding='utf-8')
off = Path('adv_beam_scheduler.cpp').read_text(encoding='utf-8')

# Token input shared by all strategies.
token_input = r'''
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
'''
base = base.replace('cin >>', 'in >>')
base = base.replace('namespace adaptive {', token_input + '\nnamespace adaptive {', 1)
# Adapt the offline solver to consume the preloaded first step.
off_lines = off.splitlines()
while off_lines and (off_lines[0].startswith('#include') or off_lines[0].strip() == 'using namespace std;'):
    off_lines.pop(0)
off = '\n'.join(off_lines)
off = off.replace('cin >>', 'in >>')
off = off.replace('static Problem readProblem() {', 'static Problem readProblem(int N_, int K_, int B_) {')
off = off.replace('''    int now = 0, incoming = 0;
    if (!(in >> p.n >> p.k >> p.b)) return p;
    p.cap.resize(p.k);''', '''    int now = 0, incoming = 0;
    p.n = N_; p.k = K_; p.b = B_;
    p.cap.resize(p.k);''')
off = off.replace('int main() {', 'int offline_main(int N, int K_, int B_) {')
off = off.replace('Problem p = readProblem();', 'Problem p = readProblem(N, K_, B_);')
off = off.replace('envInt("OFFLINE_AGENT_BUDGET_MS", 700)', 'offlineBudgetMs')
off = off.replace('int offline_main(int N, int K_, int B_) {',
                  'static int offlineBudgetMs = 650;\nstatic int offlineAttemptOverride = -1;\n\nint offline_main(int N, int K_, int B_) {')
off = off.replace('int attempts = max(0, envInt("OFFLINE_AGENT_ATTEMPTS", defaultAttempts));',
                  'int attempts = max(0, envInt("OFFLINE_AGENT_ATTEMPTS", defaultAttempts));\n    if (offlineAttemptOverride >= 0) attempts = offlineAttemptOverride;')
serial = r'''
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

'''
off = off.replace('static int envInt(const char *name, int fallback) {', serial + 'static int envInt(const char *name, int fallback) {')
off = off.replace('bool haveBest = conservativeSchedule(p, best);',
                  'bool haveBest = total > 2000 ? serialSchedule(p, best) : conservativeSchedule(p, best);')
off = off.replace('''    if (total <= 100) defaultAttempts = 320;
    else if (total <= 400) defaultAttempts = 220;
    else if (total <= 1500) defaultAttempts = 120;
    else if (total <= 6000) defaultAttempts = 48;
    else if (total <= 20000) defaultAttempts = 20;
    else defaultAttempts = 10;''', '''    if (total <= 100) defaultAttempts = 320;
    else if (total <= 400) defaultAttempts = 220;
    else if (total <= 1500) defaultAttempts = 48;
    else if (total <= 6000) defaultAttempts = 20;
    else if (total <= 20000) defaultAttempts = p.k >= 8 ? 8 : (p.k >= 4 ? 1 : 0);
    else defaultAttempts = p.k >= 8 ? 1 : 0;''')
off = off.replace('if (total <= 6000 && chrono::steady_clock::now() < deadline) {',
                  'if (chrono::steady_clock::now() < deadline) {')
off = off.replace('int rollingAttempts = max(0, envInt("ADV_BEAM_ROLLING_ITERS", 10000));',
                  'int rollingAttempts = total <= 6000 ? max(0, envInt("ADV_BEAM_ROLLING_ITERS", 10000)) : (total <= 20000 && p.k >= 8 ? 500 : 0);')
off = 'namespace offline {\n' + off + '\n}\n'

start = base.index('int main() {')
base = base[:start]
new_main = r'''int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N, K, B;
    if (!(std::cin >> N >> K >> B)) return 0;

    vector<long long> caps(K);
    for (long long &x : caps) {
        std::cin >> x;
        in.prefix.push_back(to_string(x));
    }

    int t, incoming;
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
'''
combined = base + '\n' + off + '\n' + new_main
combined = combined.replace('int t, incoming;', 'int t = 0, incoming = 0;')
Path('Solution_combined.cpp').write_text(combined, encoding='utf-8')
print('wrote', len(combined))

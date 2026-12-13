// CEP-05: Rural Fiber-Optic Network Planning
// CSE0613222 DSA II Lab | Debjeet Baral | ID 04325105101120
// Build: g++ -std=c++17 -O2 -Wall -Wextra fiber.cpp -o fiber
// Use  : ./fiber test | ./fiber bench | ./fiber run input.txt
#include <algorithm>
#include <chrono>
#include <climits>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <numeric>
#include <queue>
#include <random>
#include <string>
#include <tuple>
#include <vector>
using namespace std;
typedef long long ll;

const unsigned S = 1120;                       // personal seed
enum Status { NORMAL, MANDATORY, FORBIDDEN };
struct Edge { int u, v; ll w; int st; };

struct DSU {                                   // path compression + union by rank
    vector<int> p, r;
    DSU(int n) : p(n), r(n, 0) { iota(p.begin(), p.end(), 0); }
    int find(int x) {
        while (p[x] != x) { p[x] = p[p[x]]; x = p[x]; }   // path halving
        return x;
    }
    bool unite(int a, int b) {
        a = find(a); b = find(b);
        if (a == b) return false;
        if (r[a] < r[b]) swap(a, b);
        p[b] = a;
        if (r[a] == r[b]) ++r[a];
        return true;
    }
};

struct Plan {
    vector<int> tree;      // edges of the spanning forest
    vector<int> extra;     // mandatory edges that close a cycle (still kept)
    ll total = 0;
    int parts = 0;
};

// ---------------- Kruskal: mandatory first, forbidden never ----------------
Plan kruskal(int n, const vector<Edge>& E, int skip = -1) {
    Plan P; P.parts = n;
    DSU d(n);
    vector<pair<ll, int>> order;
    for (int i = 0; i < (int)E.size(); ++i) {
        if (i == skip || E[i].st == FORBIDDEN) continue;
        if (E[i].st == MANDATORY) {
            if (d.unite(E[i].u, E[i].v)) { P.tree.push_back(i); --P.parts; }
            else P.extra.push_back(i);
            P.total += E[i].w;
        } else order.push_back({E[i].w, i});
    }
    sort(order.begin(), order.end());
    for (auto& pr : order) {
        if (P.parts == 1) break;               // tree complete
        const Edge& e = E[pr.second];
        if (d.unite(e.u, e.v)) { P.tree.push_back(pr.second); P.total += e.w; --P.parts; }
    }
    return P;
}

// ---------------- Prim with priority_queue (lazy deletion) ----------------
Plan prim(int n, const vector<Edge>& E) {
    vector<vector<pair<int, int>>> adj(n);     // (neighbour, edge id)
    for (int i = 0; i < (int)E.size(); ++i)
        if (E[i].st != FORBIDDEN) {
            adj[E[i].u].push_back({E[i].v, i});
            adj[E[i].v].push_back({E[i].u, i});
        }
    Plan P;
    vector<char> seen(n, 0), inTree(E.size(), 0);
    typedef tuple<int, ll, int, int> Item;     // (class, cost, edge, vertex)
    for (int s = 0; s < n; ++s) {
        if (seen[s]) continue;
        ++P.parts;
        priority_queue<Item, vector<Item>, greater<Item>> pq;
        auto visit = [&](int u) {
            seen[u] = 1;
            for (auto& [v, id] : adj[u])
                if (!seen[v]) pq.push({E[id].st == MANDATORY ? 0 : 1, E[id].w, id, v});
        };
        visit(s);
        while (!pq.empty()) {
            auto [cls, w, id, v] = pq.top(); pq.pop();
            if (seen[v]) continue;
            P.tree.push_back(id); inTree[id] = 1; P.total += w;
            visit(v);
        }
    }
    for (int i = 0; i < (int)E.size(); ++i)
        if (E[i].st == MANDATORY && !inTree[i]) { P.extra.push_back(i); P.total += E[i].w; }
    return P;
}

// ---------------- Components by iterative DFS ----------------
vector<vector<int>> components(int n, const vector<Edge>& E, const Plan& P) {
    vector<vector<int>> adj(n), out;
    for (int i : P.tree) { adj[E[i].u].push_back(E[i].v); adj[E[i].v].push_back(E[i].u); }
    vector<char> seen(n, 0);
    for (int s = 0; s < n; ++s) {
        if (seen[s]) continue;
        out.push_back({});
        vector<int> st = {s}; seen[s] = 1;
        while (!st.empty()) {
            int u = st.back(); st.pop_back();
            out.back().push_back(u);
            for (int v : adj[u]) if (!seen[v]) { seen[v] = 1; st.push_back(v); }
        }
    }
    return out;
}

// ---------------- Rooted forest (BFS order, parent, parent edge) -----------
struct Forest { vector<int> order, par, pe, dep, root; };
Forest rootForest(int n, const vector<Edge>& E, const vector<int>& tree) {
    vector<vector<pair<int, int>>> adj(n);
    for (int i : tree) { adj[E[i].u].push_back({E[i].v, i}); adj[E[i].v].push_back({E[i].u, i}); }
    Forest F{{}, vector<int>(n, -1), vector<int>(n, -1), vector<int>(n, 0), vector<int>(n, -1)};
    for (int s = 0; s < n; ++s) {
        if (F.root[s] != -1) continue;
        F.root[s] = s;
        size_t head = F.order.size();
        F.order.push_back(s);
        while (head < F.order.size()) {
            int u = F.order[head++];
            for (auto& [v, id] : adj[u])
                if (F.root[v] == -1) {
                    F.root[v] = s; F.par[v] = u; F.pe[v] = id; F.dep[v] = F.dep[u] + 1;
                    F.order.push_back(v);
                }
        }
    }
    return F;
}

// ---------------- Second-best spanning tree (binary lifting) ----------------
struct Backup { bool ok = false; ll cost = 0; int add = -1, drop = -1; };
Backup secondBest(int n, const vector<Edge>& E, const Plan& P) {
    Forest F = rootForest(n, E, P.tree);
    int LOG = 1; while ((1 << LOG) < n) ++LOG;
    typedef pair<ll, int> M;                   // (max removable cost, edge id)
    vector<vector<int>> up(LOG, vector<int>(n));
    vector<vector<M>> mx(LOG, vector<M>(n, {-1, -1}));
    for (int u : F.order) {
        up[0][u] = F.par[u] < 0 ? u : F.par[u];
        if (F.pe[u] >= 0 && E[F.pe[u]].st != MANDATORY) mx[0][u] = {E[F.pe[u]].w, F.pe[u]};
        for (int j = 1; j < LOG; ++j) {
            up[j][u] = up[j - 1][up[j - 1][u]];
            mx[j][u] = max(mx[j - 1][u], mx[j - 1][up[j - 1][u]]);
        }
    }
    auto pathMax = [&](int a, int b) {
        M best{-1, -1};
        if (F.dep[a] < F.dep[b]) swap(a, b);
        for (int j = LOG - 1; j >= 0; --j)
            if (F.dep[a] - (1 << j) >= F.dep[b]) { best = max(best, mx[j][a]); a = up[j][a]; }
        if (a == b) return best;
        for (int j = LOG - 1; j >= 0; --j)
            if (up[j][a] != up[j][b]) {
                best = max({best, mx[j][a], mx[j][b]});
                a = up[j][a]; b = up[j][b];
            }
        return max({best, mx[0][a], mx[0][b]});
    };
    vector<char> used(E.size(), 0);
    for (int i : P.tree) used[i] = 1;
    Backup B; ll bestDelta = LLONG_MAX;
    for (int i = 0; i < (int)E.size(); ++i) {
        if (used[i] || E[i].st != NORMAL || E[i].u == E[i].v) continue;
        if (F.root[E[i].u] != F.root[E[i].v]) continue;
        M m = pathMax(E[i].u, E[i].v);
        if (m.second >= 0 && E[i].w - m.first < bestDelta) {
            bestDelta = E[i].w - m.first; B.ok = true; B.add = i; B.drop = m.second;
        }
    }
    if (B.ok) B.cost = P.total + bestDelta;
    return B;
}
// Alternative: delete each tree edge in turn and run Kruskal again, O(n m log m)
Backup secondBestNaive(int n, const vector<Edge>& E, const Plan& P) {
    Backup B;
    for (int i : P.tree) {
        if (E[i].st == MANDATORY) continue;
        Plan Q = kruskal(n, E, i);
        if (Q.parts == P.parts && (!B.ok || Q.total < B.cost)) { B.ok = true; B.cost = Q.total; B.drop = i; }
    }
    return B;
}

// ---------------- Cheapest repair for every single-link failure ------------
// result[edge id] = replacement edge id, or -1 when no replacement exists
vector<int> replacements(int n, const vector<Edge>& E, const Plan& P) {
    Forest F = rootForest(n, E, P.tree);
    vector<char> used(E.size(), 0);
    for (int i : P.tree) used[i] = 1;
    vector<pair<ll, int>> cand;
    for (int i = 0; i < (int)E.size(); ++i)
        if (!used[i] && E[i].st != FORBIDDEN && E[i].u != E[i].v)
            cand.push_back({E[i].st == MANDATORY ? 0 : E[i].w, i});   // built = free
    sort(cand.begin(), cand.end());
    DSU d(n);
    vector<int> top(n); iota(top.begin(), top.end(), 0);   // highest node of a set
    vector<int> rep(E.size(), -1);
    for (auto& [w, id] : cand) {
        int a = E[id].u, b = E[id].v;
        if (F.root[a] != F.root[b]) continue;
        a = top[d.find(a)]; b = top[d.find(b)];
        while (a != b) {
            if (F.dep[a] < F.dep[b]) swap(a, b);
            rep[F.pe[a]] = id;
            int up = top[d.find(F.par[a])];
            d.unite(a, F.par[a]);
            top[d.find(a)] = up;
            a = up;
        }
    }
    return rep;
}

// ---------------- Budget rule: which centres to defer ----------------
struct Deferral { vector<int> deferred; ll cost = 0; bool feasible = true; };

vector<char> protectedNodes(int n, const vector<Edge>& E, const Forest& F) {
    vector<char> keep(n, 0);
    for (int v = 0; v < n; ++v) if (F.par[v] < 0) keep[v] = 1;      // roots / HQ
    for (const Edge& e : E) if (e.st == MANDATORY) keep[e.u] = keep[e.v] = 1;
    return keep;
}
// Rule 1: repeatedly drop the leaf with the most expensive link
Deferral pruneLeaf(int n, const vector<Edge>& E, const Plan& P, ll B) {
    Forest F = rootForest(n, E, P.tree);
    vector<char> keep = protectedNodes(n, E, F);
    vector<int> kids(n, 0);
    for (int v = 0; v < n; ++v) if (F.par[v] >= 0) ++kids[F.par[v]];
    priority_queue<pair<ll, int>> pq;
    for (int v = 0; v < n; ++v) if (!kids[v] && !keep[v]) pq.push({E[F.pe[v]].w, v});
    Deferral D; D.cost = P.total;
    while (D.cost > B && !pq.empty()) {
        auto [w, v] = pq.top(); pq.pop();
        D.cost -= w; D.deferred.push_back(v);
        int u = F.par[v];
        if (--kids[u] == 0 && !keep[u]) pq.push({E[F.pe[u]].w, u});
    }
    D.feasible = D.cost <= B;
    return D;
}
// Rule 2: repeatedly drop the branch with the highest cost per centre
Deferral pruneBranch(int n, const vector<Edge>& E, const Plan& P, ll B) {
    Forest F = rootForest(n, E, P.tree);
    vector<char> keep = protectedNodes(n, E, F), gone(n, 0);
    Deferral D; D.cost = P.total;
    vector<ll> sum(n); vector<int> sz(n); vector<char> lock(n);
    while (D.cost > B) {
        for (int v = 0; v < n; ++v) {
            sum[v] = (F.pe[v] >= 0 ? E[F.pe[v]].w : 0); sz[v] = 1; lock[v] = keep[v];
        }
        for (int i = n - 1; i >= 0; --i) {
            int v = F.order[i], u = F.par[v];
            if (u < 0 || gone[v]) continue;
            sum[u] += sum[v]; sz[u] += sz[v]; lock[u] |= lock[v];
        }
        int best = -1;
        for (int v = 0; v < n; ++v)
            if (!gone[v] && !lock[v] &&
                (best < 0 || (long double)sum[v] * sz[best] > (long double)sum[best] * sz[v]))
                best = v;
        if (best < 0) break;
        D.cost -= sum[best];
        for (int v : F.order)                   // BFS order: parents come first
            if (!gone[v] && (v == best || (F.par[v] >= 0 && gone[F.par[v]]))) {
                gone[v] = 1; D.deferred.push_back(v);
            }
    }
    D.feasible = D.cost <= B;
    return D;
}
Deferral planBudget(int n, const vector<Edge>& E, const Plan& P, ll B) {
    Deferral a = pruneLeaf(n, E, P, B), b = pruneBranch(n, E, P, B);
    if (a.feasible != b.feasible) return a.feasible ? a : b;
    if (a.deferred.size() != b.deferred.size()) return a.deferred.size() < b.deferred.size() ? a : b;
    return a.cost <= b.cost ? a : b;
}

// ---------------- Data generation (all values from the single rng) ----------
vector<Edge> makeGraph(int n, int m, mt19937& rng, int pMand, int pForb) {
    uniform_int_distribution<int> cost(1, 1000000), node(0, n - 1), pct(1, 100);
    vector<Edge> E; E.reserve(m);
    auto status = [&]() {
        int p = pct(rng);
        return p <= pMand ? MANDATORY : p <= pMand + pForb ? FORBIDDEN : NORMAL;
    };
    for (int v = 1; v < n && (int)E.size() < m; ++v) {   // random backbone
        int u = uniform_int_distribution<int>(0, v - 1)(rng);
        ll w = cost(rng);
        E.push_back({u, v, w, status()});
    }
    while ((int)E.size() < m) {
        int u = node(rng), v = node(rng);
        if (u == v) continue;
        ll w = cost(rng);
        E.push_back({u, v, w, status()});
    }
    return E;
}

double timeMs(const function<void()>& f) {
    auto a = chrono::steady_clock::now();
    f();
    return chrono::duration<double, milli>(chrono::steady_clock::now() - a).count();
}
double median3(const function<void()>& f) {
    double v[3];
    for (double& x : v) x = timeMs(f);
    sort(v, v + 3);
    return v[1];
}

// ---------------- File mode (teacher input) ----------------
// Format: n m B, then m lines "u v cost status" (status: normal/mandatory/forbidden).
// Centres are numbered 1..n; centre 1 is the upazila headquarters.
int runFile(const char* path) {
    ifstream in(path);
    if (!in) { cout << "Cannot open " << path << "\n"; return 1; }
    int n, m; ll B;
    if (!(in >> n >> m >> B) || n < 1 || n > 10000 || m < 0 || m > 200000) {
        cout << "Invalid header\n"; return 1;
    }
    vector<Edge> E(m);
    for (Edge& e : E) {
        string s;
        if (!(in >> e.u >> e.v >> e.w >> s) || e.u < 1 || e.v < 1 || e.u > n || e.v > n || e.w < 0) {
            cout << "Invalid link\n"; return 1;
        }
        --e.u; --e.v;
        e.st = s[0] == 'm' ? MANDATORY : s[0] == 'f' ? FORBIDDEN : NORMAL;
    }
    Plan P = kruskal(n, E);
    auto show = [&](int i) {
        cout << E[i].u + 1 << "-" << E[i].v + 1 << " (" << E[i].w << ")";
    };
    cout << "Chosen links:\n";
    for (const vector<int>* list : {&P.tree, &P.extra})
        for (int i : *list) {
            cout << "  "; show(i);
            cout << (E[i].st == MANDATORY ? " mandatory" : "") << "\n";
        }
    ll fixedCost = 0;
    for (const Edge& e : E) if (e.st == MANDATORY) fixedCost += e.w;
    cout << "Total cost = " << P.total << " (new construction = " << P.total - fixedCost << ")\n";
    if (P.parts > 1) {
        cout << "Network cannot be fully connected. Components:\n";
        int k = 0;
        for (auto& c : components(n, E, P)) {
            sort(c.begin(), c.end());
            cout << "  C" << ++k << ":";
            for (int v : c) cout << ' ' << v + 1;
            cout << '\n';
        }
    }
    Backup b = secondBest(n, E, P);
    if (b.ok) {
        cout << "Best backup network cost = " << b.cost << " (add "; show(b.add);
        cout << ", drop "; show(b.drop); cout << ")\n";
    } else cout << "No backup network exists\n";
    vector<int> rep = replacements(n, E, P);
    cout << "If a chosen link fails:\n";
    for (int i : P.tree) {
        cout << "  "; show(i);
        if (rep[i] < 0) cout << " -> no replacement (single point of failure)\n";
        else { cout << " -> use "; show(rep[i]); cout << "\n"; }
    }
    if (P.total > B) {
        Deferral D = planBudget(n, E, P, B);
        cout << "Budget " << B << " exceeded. Defer centres:";
        sort(D.deferred.begin(), D.deferred.end());
        for (int v : D.deferred) cout << ' ' << v + 1;
        cout << "\nCost after deferral = " << D.cost
             << (D.feasible ? "" : " (still above budget: protected links alone exceed B)") << '\n';
    } else cout << "Within budget " << B << "\n";
    return 0;
}

// ---------------- Tests ----------------
void report(const string& name, const string& expected, const string& actual) {
    cout << "TEST|" << name << "|" << expected << "|" << actual << "|"
         << (expected == actual ? "PASS" : "FAIL") << "\n";
}
string str(ll x) { return to_string(x); }

void tests(mt19937& rng) {
    // worked example (centres 1..5 stored as 0..4)
    vector<Edge> ex = {{0,1,4,NORMAL},{0,2,3,NORMAL},{1,2,2,FORBIDDEN},{1,3,5,MANDATORY},
                       {2,3,6,NORMAL},{2,4,7,NORMAL},{3,4,8,NORMAL}};
    Plan P = kruskal(5, ex);
    report("Worked example: constrained MST cost", "19", str(P.total));
    report("Worked example: Prim agrees", "19", str(prim(5, ex).total));
    report("Worked example: second-best cost", "20", str(secondBest(5, ex, P).cost));
    report("One centre, no links", "0", str(kruskal(1, {}).total));
    vector<Edge> dis = {{0,1,4,NORMAL},{2,3,5,NORMAL},{1,2,1,FORBIDDEN}};
    Plan Q = kruskal(4, dis);
    report("Only forbidden link joins two parts", "2", str(components(4, dis, Q).size()));
    report("Forest has no second-best tree", "none", secondBest(4, dis, Q).ok ? "some" : "none");
    vector<Edge> cyc = {{0,1,9,MANDATORY},{1,2,9,MANDATORY},{0,2,9,MANDATORY}};
    Plan C = kruskal(3, cyc);
    report("Mandatory links forming a cycle are all kept", "27", str(C.total));
    vector<Edge> br = {{0,1,4,NORMAL}};
    report("Bridge has no replacement", "-1", str(replacements(2, br, kruskal(2, br))[0]));
    vector<Edge> ce = {{0,1,100,NORMAL},{1,2,1,NORMAL},{0,3,50,NORMAL}};
    Plan R = kruskal(4, ce);
    report("Budget counter-example: leaf rule defers", "3", str(pruneLeaf(4, ce, R, 60).deferred.size()));
    report("Budget counter-example: branch rule defers", "2", str(pruneBranch(4, ce, R, 60).deferred.size()));

    const int T = 500;
    int ok1 = 0, ok2 = 0, ok3 = 0;
    for (int t = 0; t < T; ++t) {
        int n = uniform_int_distribution<int>(2, 6)(rng);
        int m = uniform_int_distribution<int>(1, 12)(rng);
        vector<Edge> E = makeGraph(n, m, rng, 10, 10);
        for (auto& e : E) e.w = 1 + e.w % 20;
        Plan A = kruskal(n, E), Bp = prim(n, E);
        ok1 += A.total == Bp.total && A.parts == Bp.parts;
        // brute force: all spanning forests containing the mandatory forest
        vector<int> req; vector<char> isReq(E.size(), 0);
        for (int i : A.tree) if (E[i].st == MANDATORY) { req.push_back(i); isReq[i] = 1; }
        ll extraCost = 0; for (int i : A.extra) extraCost += E[i].w;
        vector<ll> costs;
        for (int mask = 0; mask < (1 << m); ++mask) {
            if (__builtin_popcount(mask) != n - A.parts) continue;
            DSU d(n); bool good = true; ll c = extraCost;
            for (int i = 0; i < m && good; ++i) {
                bool in = mask >> i & 1;
                if (isReq[i] && !in) good = false;
                if (!in) continue;
                if (E[i].st == FORBIDDEN || (E[i].st == MANDATORY && !isReq[i])) good = false;
                else { good &= d.unite(E[i].u, E[i].v); c += E[i].w; }
            }
            if (good) costs.push_back(c);
        }
        sort(costs.begin(), costs.end());
        Backup b = secondBest(n, E, A), nb = secondBestNaive(n, E, A);
        bool same = costs.size() < 2 ? !b.ok : (b.ok && b.cost == costs[1] && nb.cost == costs[1]);
        ok2 += !costs.empty() && costs[0] == A.total && same;
        vector<int> rep = replacements(n, E, A);
        bool r = true;
        for (int i : A.tree) {
            Plan W = kruskal(n, E, i);
            ll mine = rep[i] < 0 ? -1 : A.total - E[i].w + (E[rep[i]].st == MANDATORY ? 0 : E[rep[i]].w);
            if (W.parts > A.parts) r &= rep[i] < 0;
            else if (E[i].st != MANDATORY) r &= mine == W.total;
        }
        ok3 += r;
    }
    string full = str(T) + "/" + str(T);
    report("Random: Kruskal cost equals Prim cost", full, str(ok1) + "/" + str(T));
    report("Random: MST and second-best vs brute force", full, str(ok2) + "/" + str(T));
    report("Random: link replacement vs re-running Kruskal", full, str(ok3) + "/" + str(T));

    // budget heuristics against the exact optimum on the MST
    const int G = 300;
    int optLeaf = 0, optBranch = 0, optBoth = 0, short1 = 0;
    for (int t = 0; t < G; ++t) {
        int n = 12;
        vector<Edge> E = makeGraph(n, 24, rng, 0, 0);
        Plan A = kruskal(n, E);
        ll B = A.total * uniform_int_distribution<int>(30, 90)(rng) / 100;
        Forest F = rootForest(n, E, A.tree);
        int best = 0;
        for (int mask = 1; mask < (1 << n); mask += 2) {      // centre 0 always kept
            ll c = 0; bool closed = true;
            for (int v = 1; v < n; ++v)
                if (mask >> v & 1) { closed &= (mask >> F.par[v]) & 1; c += E[F.pe[v]].w; }
            if (closed && c <= B) best = max(best, __builtin_popcount(mask));
        }
        int a = n - (int)pruneLeaf(n, E, A, B).deferred.size();
        int b = n - (int)pruneBranch(n, E, A, B).deferred.size();
        int c = n - (int)planBudget(n, E, A, B).deferred.size();
        optLeaf += a == best; optBranch += b == best; optBoth += c == best;
        short1 = max(short1, best - c);
    }
    printf("BUDGET|%d|%d|%d|%d|%d\n", G, optLeaf, optBranch, optBoth, short1);
}

// ---------------- Benchmarks ----------------
void benchOne(const char* tag, int n, int m, mt19937& rng) {
    vector<Edge> E = makeGraph(n, m, rng, 1, 5);
    Plan a, b;
    double tk = median3([&] { a = kruskal(n, E); });
    double tp = median3([&] { b = prim(n, E); });
    printf("%s|%d|%d|%.2f|%.2f|%lld|%s|%d\n", tag, n, m, tk, tp, a.total,
           a.total == b.total ? "yes" : "NO", a.parts);
}
void bench(mt19937& rng) {
    for (int n : {1000, 2000, 5000, 10000}) benchOne("SPARSE", n, 2 * n, rng);
    benchOne("SPARSE", 10000, 200000, rng);
    for (int n : {500, 1000, 1500, 2000}) benchOne("DENSE", n, n * n / 4, rng);
    for (int n : {500, 1000, 2000, 4000, 10000}) {
        vector<Edge> E = makeGraph(n, 4 * n, rng, 1, 5);
        Plan P = kruskal(n, E);
        Backup a, b;
        double t1 = median3([&] { a = secondBest(n, E, P); });
        double t2 = -1;
        if (n <= 4000) t2 = timeMs([&] { b = secondBestNaive(n, E, P); });
        vector<int> rep;
        double t3 = median3([&] { rep = replacements(n, E, P); });
        int bridges = 0; for (int i : P.tree) bridges += rep[i] < 0;
        printf("BACKUP|%d|%d|%.2f|%.2f|%.2f|%lld|%lld|%d|%s\n", n, 4 * n, t1, t2, t3,
               P.total, a.cost, bridges, t2 < 0 ? "-" : (a.cost == b.cost ? "yes" : "NO"));
    }
    for (int n : {1000, 2000, 5000, 10000}) {
        vector<Edge> E = makeGraph(n, 2 * n, rng, 1, 5);
        Plan P = kruskal(n, E);
        ll B = P.total * 8 / 10;
        Deferral a, b;
        double t1 = median3([&] { a = pruneLeaf(n, E, P, B); });
        double t2 = timeMs([&] { b = pruneBranch(n, E, P, B); });
        printf("DEFER|%d|%lld|%lld|%zu|%.2f|%zu|%.2f\n", n, P.total, B,
               a.deferred.size(), t1, b.deferred.size(), t2);
    }
}

int main(int argc, char** argv) {
    mt19937 rng(S);                       // the one and only generator
    cout << "Seed S = " << S << endl;
    string mode = argc > 1 ? argv[1] : "test";
    if (mode == "run" && argc > 2) return runFile(argv[2]);
    if (mode == "test") tests(rng);
    else if (mode == "bench") bench(rng);
    else cout << "Usage: fiber test | bench | run input.txt\n";
    return 0;
}

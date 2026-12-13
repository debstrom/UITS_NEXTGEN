// CEP-01: Metro Rail Smart-Card Transaction Auditor
// CSE0613222 DSA II Lab | Debjeet Baral | ID 04325105101120
// Build: g++ -std=c++17 -O2 -Wall -Wextra metro.cpp -o metro
// Use  : ./metro test | ./metro bench | ./metro full | ./metro run input.txt
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <queue>
#include <random>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;

const unsigned S = 1120;               // personal seed
const uint32_t DAY = 72000;            // 20 service hours in seconds
const int MAXST = 256;                 // station ids 0..255

struct Tap { uint32_t t, card; uint8_t station, type; };   // 12 bytes
using Log = vector<Tap>;
static long long comps = 0;            // key comparisons of the last sort

bool byTime(const Tap& a, const Tap& b) { ++comps; return a.t < b.t; }
bool byCard(const Tap& a, const Tap& b) { ++comps; return a.card < b.card; }
typedef bool (*Cmp)(const Tap&, const Tap&);

// ---------------- Merge Sort (stable, O(n log n), O(n) extra) ----------------
void mergeRec(Log& a, Log& tmp, size_t lo, size_t hi, Cmp less) {   // [lo,hi)
    if (hi - lo < 2) return;
    size_t mid = lo + (hi - lo) / 2;
    mergeRec(a, tmp, lo, mid, less);
    mergeRec(a, tmp, mid, hi, less);
    size_t i = lo, j = mid, k = lo;
    while (i < mid && j < hi) tmp[k++] = less(a[j], a[i]) ? a[j++] : a[i++];
    while (i < mid) tmp[k++] = a[i++];
    while (j < hi) tmp[k++] = a[j++];
    copy(tmp.begin() + lo, tmp.begin() + hi, a.begin() + lo);
}
void mergeSort(Log& a, Cmp less = byTime) {
    Log tmp(a.size());
    mergeRec(a, tmp, 0, a.size(), less);
}

// ---------------- Quick Sort (Hoare partition, three pivot rules) ------------
enum Pivot { FIRST, RANDOM, MEDIAN3 };

void quickRec(Log& a, long lo, long hi, Pivot rule, mt19937& rng) {
    while (lo < hi) {
        long p = lo;
        if (rule == RANDOM) p = uniform_int_distribution<long>(lo, hi)(rng);
        if (rule == MEDIAN3) {
            long m = lo + (hi - lo) / 2;
            uint32_t x = a[lo].t, y = a[m].t, z = a[hi].t;
            if ((x <= y && y <= z) || (z <= y && y <= x)) p = m;
            else if ((y <= x && x <= z) || (z <= x && x <= y)) p = lo;
            else p = hi;
        }
        swap(a[lo], a[p]);
        Tap pv = a[lo];
        long i = lo - 1, j = hi + 1;
        while (true) {
            do ++i; while (byTime(a[i], pv));
            do --j; while (byTime(pv, a[j]));
            if (i >= j) break;
            swap(a[i], a[j]);
        }
        // recurse on the smaller side only: stack depth stays O(log n)
        if (j - lo < hi - j) { quickRec(a, lo, j, rule, rng); lo = j + 1; }
        else                 { quickRec(a, j + 1, hi, rule, rng); hi = j; }
    }
}
void quickSort(Log& a, Pivot rule, mt19937& rng) {
    if (!a.empty()) quickRec(a, 0, (long)a.size() - 1, rule, rng);
}

// Repair one log: keep if ordered, reverse if fully reversed, else Merge Sort.
string repairLog(Log& a) {
    bool up = true, down = true;
    for (size_t i = 1; i < a.size(); ++i) {
        if (a[i].t < a[i - 1].t) up = false;
        if (a[i].t > a[i - 1].t) down = false;
    }
    if (up) return "already sorted";
    if (down) { reverse(a.begin(), a.end()); return "reversed"; }
    mergeSort(a);
    return "merge sorted";
}

// ---------------- Merging k sorted logs ----------------
Log mergeTwo(const Log& x, const Log& y) {
    Log out; out.reserve(x.size() + y.size());
    size_t i = 0, j = 0;
    while (i < x.size() && j < y.size())
        out.push_back(y[j].t < x[i].t ? y[j++] : x[i++]);   // ties: left first
    out.insert(out.end(), x.begin() + i, x.end());
    out.insert(out.end(), y.begin() + j, y.end());
    return out;
}
Log mergeDC(const vector<Log>& logs, int lo, int hi) {      // [lo,hi)
    if (hi - lo == 0) return {};
    if (hi - lo == 1) return logs[lo];
    int mid = (lo + hi) / 2;
    return mergeTwo(mergeDC(logs, lo, mid), mergeDC(logs, mid, hi));
}
Log mergeHeap(const vector<Log>& logs) {                    // alternative B
    typedef pair<uint32_t, int> P;                          // (time, log no.)
    priority_queue<P, vector<P>, greater<P>> pq;
    vector<size_t> pos(logs.size(), 0);
    size_t n = 0;
    for (size_t i = 0; i < logs.size(); ++i) {
        n += logs[i].size();
        if (!logs[i].empty()) pq.push({logs[i][0].t, (int)i});
    }
    Log out; out.reserve(n);
    while (!pq.empty()) {
        int i = pq.top().second; pq.pop();
        out.push_back(logs[i][pos[i]++]);
        if (pos[i] < logs[i].size()) pq.push({logs[i][pos[i]].t, i});
    }
    return out;
}
Log mergeConcat(const vector<Log>& logs) {                  // alternative C
    Log out;
    for (const Log& l : logs) out.insert(out.end(), l.begin(), l.end());
    mergeSort(out);
    return out;
}

// ---------------- Range-count queries ----------------
using Index = vector<vector<uint32_t>>;
Index buildIndex(const Log& merged) {
    Index ix(MAXST);
    for (const Tap& r : merged) ix[r.station].push_back(r.t);  // stays sorted
    return ix;
}
long countBinary(const Index& ix, int s, uint32_t t1, uint32_t t2) {
    if (s < 0 || s >= MAXST || t1 > t2) return 0;
    const auto& v = ix[s];
    return upper_bound(v.begin(), v.end(), t2) - lower_bound(v.begin(), v.end(), t1);
}
long countLinear(const Index& ix, int s, uint32_t t1, uint32_t t2) {
    if (s < 0 || s >= MAXST) return 0;
    long c = 0;
    for (uint32_t t : ix[s]) c += (t >= t1 && t <= t2);
    return c;
}

// ---------------- Suspicious cards (same station within 60 s) ----------------
vector<uint32_t> suspiciousSort(const Log& merged) {
    Log a = merged;                 // already in time order
    mergeSort(a, byCard);           // stable => ordered by (cardId, timestamp)
    vector<uint32_t> out;
    long long last[MAXST];
    vector<int> used;
    fill(last, last + MAXST, -1);
    for (size_t i = 0; i < a.size(); ++i) {
        if (i == 0 || a[i].card != a[i - 1].card) {
            for (int s : used) last[s] = -1;
            used.clear();
        }
        int s = a[i].station;
        if (last[s] >= 0 && a[i].t - last[s] <= 60 &&
            (out.empty() || out.back() != a[i].card)) out.push_back(a[i].card);
        if (last[s] < 0) used.push_back(s);
        last[s] = a[i].t;
    }
    return out;
}
vector<uint32_t> suspiciousHash(const Log& merged) {        // alternative
    unordered_map<uint64_t, uint32_t> last;
    set<uint32_t> bad;
    for (const Tap& r : merged) {
        uint64_t key = ((uint64_t)r.card << 8) | r.station;
        auto it = last.find(key);
        if (it != last.end() && r.t - it->second <= 60) bad.insert(r.card);
        last[key] = r.t;
    }
    return vector<uint32_t>(bad.begin(), bad.end());
}

// ---------------- Data generation (all values from the single rng) -----------
vector<Log> makeLogs(size_t n, int k, mt19937& rng) {
    uniform_int_distribution<uint32_t> tm(0, DAY - 1), card(1, 500000);
    uniform_int_distribution<int> ty(0, 1), pct(1, 100);
    vector<Log> logs(k);
    for (int s = 0; s < k; ++s) {
        size_t len = n / k + (s < (int)(n % k) ? 1 : 0);
        vector<uint32_t> times(len);
        for (auto& x : times) x = tm(rng);
        sort(times.begin(), times.end());            // a healthy gate log
        logs[s].resize(len);
        for (size_t i = 0; i < len; ++i) {
            Tap r{times[i], card(rng), (uint8_t)(s + 1), (uint8_t)ty(rng)};
            if (i && pct(rng) == 1 && r.t - logs[s][i - 1].t <= 60)
                r.card = logs[s][i - 1].card;         // planted double tap
            logs[s][i] = r;
        }
    }
    return logs;
}
void shuffleLog(Log& a, mt19937& rng) {
    for (size_t i = a.size(); i > 1; --i)
        swap(a[i - 1], a[uniform_int_distribution<size_t>(0, i - 1)(rng)]);
}
struct Query { int s; uint32_t t1, t2; };
vector<Query> makeQueries(int q, int k, mt19937& rng) {
    uniform_int_distribution<int> st(1, k);
    uniform_int_distribution<uint32_t> tm(0, DAY - 1);
    vector<Query> v(q);
    for (auto& x : v) {
        x.s = st(rng);
        uint32_t a = tm(rng), b = tm(rng);
        x.t1 = min(a, b); x.t2 = max(a, b);
    }
    return v;
}

// ---------------- Utilities ----------------
double timeMs(const function<void()>& f) {
    auto a = chrono::steady_clock::now();
    f();
    return chrono::duration<double, milli>(chrono::steady_clock::now() - a).count();
}
template <class Setup, class Run> double median3(Setup setup, Run run) {
    double v[3];
    for (double& x : v) { setup(); x = timeMs(run); }
    sort(v, v + 3);
    return v[1];
}
long peakKB() {                       // Linux: peak resident memory
    ifstream f("/proc/self/status");
    string k;
    while (f >> k) {
        if (k == "VmHWM:") { long v; f >> v; return v; }
        getline(f, k);
    }
    return -1;
}
bool sameLog(const Log& a, const Log& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (a[i].t != b[i].t || a[i].card != b[i].card ||
            a[i].station != b[i].station || a[i].type != b[i].type) return false;
    return true;
}

// ---------------- File mode (teacher input) ----------------
// Format: k, then for each log: n_i and n_i lines "timestamp cardId stationId E|X",
// then Q and Q lines "s t1 t2".
int runFile(const char* path) {
    ifstream in(path);
    if (!in) { cout << "Cannot open " << path << "\n"; return 1; }
    int k;
    if (!(in >> k) || k < 0 || k > 16) { cout << "Invalid k\n"; return 1; }
    vector<Log> logs(k);
    for (int i = 0; i < k; ++i) {
        size_t n;
        if (!(in >> n) || n > 2000000) { cout << "Invalid log size\n"; return 1; }
        logs[i].resize(n);
        for (Tap& r : logs[i]) {
            int st; string ty;
            if (!(in >> r.t >> r.card >> st >> ty) || st < 0 || st >= MAXST) {
                cout << "Invalid record\n"; return 1;
            }
            r.station = (uint8_t)st;
            r.type = (ty == "X" || ty == "exit" || ty == "1");
        }
        string how = repairLog(logs[i]);
        cout << "Log " << i + 1 << ": " << how << "\n";
    }
    Log merged = mergeDC(logs, 0, k);
    ofstream out("merged_log.txt");
    out << "Seed S = " << S << "\n";
    for (const Tap& r : merged)
        out << r.t << ' ' << r.card << ' ' << (int)r.station << ' '
            << (r.type ? 'X' : 'E') << '\n';
    cout << "Merged " << merged.size() << " records -> merged_log.txt\n";
    auto bad = suspiciousSort(merged);
    cout << "Suspicious cards (" << bad.size() << "):";
    for (auto c : bad) cout << ' ' << c;
    cout << '\n';
    Index ix = buildIndex(merged);
    int q;
    if (!(in >> q)) return 0;
    for (int i = 0; i < q; ++i) {
        int s; uint32_t a, b;
        if (!(in >> s >> a >> b)) break;
        cout << "Query " << i + 1 << ": station " << s << " [" << a << ", " << b
             << "] -> " << countBinary(ix, s, a, b) << '\n';
    }
    return 0;
}

// ---------------- Tests ----------------
void report(const string& name, const string& expected, const string& actual) {
    cout << "TEST|" << name << "|" << expected << "|" << actual << "|"
         << (expected == actual ? "PASS" : "FAIL") << "\n";
}
string listOf(const vector<uint32_t>& v) {
    if (v.empty()) return "none";
    string s;
    for (auto x : v) s += (s.empty() ? "" : ",") + to_string(x);
    return s;
}
void tests(mt19937& rng) {
    vector<Log> none;
    report("No logs (k = 0)", "0 records", to_string(mergeDC(none, 0, 0).size()) + " records");
    vector<Log> ex = {{{100, 7, 1, 0}, {400, 9, 1, 1}}, {{100, 5, 2, 0}, {130, 7, 2, 0}}};
    Log m = mergeDC(ex, 0, 2);
    string order;
    for (auto& r : m) order += (order.empty() ? "" : ",") + to_string(r.card);
    report("Equal timestamps keep log order", "7,5,7,9", order);
    Log d = {{10, 1, 1, 0}, {70, 1, 1, 0}};
    report("Gap exactly 60 s is flagged", "1", listOf(suspiciousSort(d)));
    d[1].t = 71;
    report("Gap 61 s is not flagged", "none", listOf(suspiciousSort(d)));
    Log e = {{0, 4, 1, 0}, {20, 4, 2, 0}, {40, 4, 1, 0}};
    report("Same station split by another station", "4", listOf(suspiciousSort(e)));
    Index ix = buildIndex(m);
    report("Query bounds are inclusive", "2", to_string(countBinary(ix, 1, 100, 400)));
    report("Query with t1 > t2", "0", to_string(countBinary(ix, 1, 400, 100)));
    report("Unknown station", "0", to_string(countBinary(ix, 9, 0, 500)));
    Log r = {{9, 1, 1, 0}, {5, 2, 1, 0}, {1, 3, 1, 0}};
    report("Reverse-sorted log is reversed", "reversed", repairLog(r));
    Log one = {{5, 1, 1, 0}};
    report("Single record", "already sorted", repairLog(one));

    int ok1 = 0, ok2 = 0, ok3 = 0, ok4 = 0;
    const int T = 200;
    for (int t = 0; t < T; ++t) {
        int k = uniform_int_distribution<int>(1, 16)(rng);
        size_t n = uniform_int_distribution<size_t>(1, 400)(rng);
        auto logs = makeLogs(n, k, rng);
        for (auto& l : logs)                       // force many double taps
            for (auto& x : l) x.card = 1 + x.card % 20;
        Log ref;
        for (auto& l : logs) ref.insert(ref.end(), l.begin(), l.end());
        stable_sort(ref.begin(), ref.end(), [](const Tap& a, const Tap& b) { return a.t < b.t; });
        Log got = mergeDC(logs, 0, k);
        ok1 += sameLog(got, ref) && sameLog(mergeHeap(logs), ref);
        set<uint32_t> brute;
        for (size_t i = 0; i < ref.size(); ++i)
            for (size_t j = i + 1; j < ref.size(); ++j)
                if (ref[i].card == ref[j].card && ref[i].station == ref[j].station &&
                    ref[j].t - ref[i].t <= 60) brute.insert(ref[i].card);
        vector<uint32_t> bv(brute.begin(), brute.end());
        ok2 += suspiciousSort(got) == bv && suspiciousHash(got) == bv;
        Index x = buildIndex(got);
        bool q3 = true;
        for (auto& q : makeQueries(20, k, rng))
            q3 &= countBinary(x, q.s, q.t1, q.t2) == countLinear(x, q.s, q.t1, q.t2);
        ok3 += q3;
        Log a = ref; shuffleLog(a, rng);
        bool all = true;
        for (int p = 0; p < 3; ++p) {
            Log b = a; quickSort(b, (Pivot)p, rng);
            for (size_t i = 0; i < b.size(); ++i) all &= b[i].t == ref[i].t;
        }
        Log c = a; mergeSort(c);
        for (size_t i = 0; i < c.size(); ++i) all &= c[i].t == ref[i].t;
        ok4 += all;
    }
    string full = to_string(T) + "/" + to_string(T);
    report("Random: D&C and heap merge vs std::stable_sort", full, to_string(ok1) + "/" + to_string(T));
    report("Random: duplicate detection vs O(n^2) brute force", full, to_string(ok2) + "/" + to_string(T));
    report("Random: binary search vs linear scan", full, to_string(ok3) + "/" + to_string(T));
    report("Random: all four sorts give sorted keys", full, to_string(ok4) + "/" + to_string(T));
}

// ---------------- Benchmarks ----------------
void benchMerge(mt19937& rng) {
    for (size_t n : {125000, 250000, 500000, 1000000, 2000000}) {
        auto logs = makeLogs(n, 16, rng);
        Log out;
        double a = median3([&] { out.clear(); }, [&] { out = mergeDC(logs, 0, 16); });
        double b = median3([&] { out.clear(); }, [&] { out = mergeHeap(logs); });
        double c = median3([&] { out.clear(); }, [&] { out = mergeConcat(logs); });
        printf("MERGE|%zu|%.2f|%.2f|%.2f\n", n, a, b, c);
    }
    for (int k : {2, 4, 8, 16}) {
        auto logs = makeLogs(1000000, k, rng);
        Log out;
        double a = median3([&] { out.clear(); }, [&] { out = mergeDC(logs, 0, k); });
        printf("MERGEK|%d|%.2f\n", k, a);
    }
}
void benchSort(mt19937& rng) {
    const char* kinds[] = {"Random", "Sorted", "Reverse", "Duplicates"};
    for (size_t n : {10000, 20000, 40000, 80000, 125000}) {
        for (int kind = 0; kind < 4; ++kind) {
            Log base(n);
            uniform_int_distribution<uint32_t> tm(0, 1000000), few(0, 99);
            for (size_t i = 0; i < n; ++i)
                base[i] = {kind == 3 ? few(rng) : tm(rng), (uint32_t)i, 1, 0};
            if (kind == 1 || kind == 2)
                stable_sort(base.begin(), base.end(), [](const Tap& a, const Tap& b) { return a.t < b.t; });
            if (kind == 2) reverse(base.begin(), base.end());
            for (int alg = 0; alg < 4; ++alg) {
                // first-element pivot is quadratic on ordered data: stop at 80000
                if (alg == 1 && n > 80000 && (kind == 1 || kind == 2)) continue;
                Log w;
                double ms = median3([&] { w = base; comps = 0; }, [&] {
                    if (alg == 0) mergeSort(w);
                    else quickSort(w, (Pivot)(alg - 1), rng);
                });
                printf("SORT|%zu|%s|%d|%.2f|%lld\n", n, kinds[kind], alg, ms, comps);
                fflush(stdout);
            }
            Log r;                        // adaptive repair uses no random values
            double ms = median3([&] { r = base; }, [&] { repairLog(r); });
            printf("REPAIR|%zu|%s|%.2f\n", n, kinds[kind], ms);
        }
    }
}
void benchQuery(mt19937& rng) {
    for (size_t n : {125000, 250000, 500000, 1000000, 2000000}) {
        auto logs = makeLogs(n, 16, rng);
        Log m = mergeDC(logs, 0, 16);
        Index ix;
        double build = median3([&] { ix.clear(); }, [&] { ix = buildIndex(m); });
        auto qs = makeQueries(100000, 16, rng);
        long long s1 = 0, s2 = 0, s3 = 0;
        double bin = median3([&] { s1 = 0; }, [&] {
            for (auto& q : qs) s1 += countBinary(ix, q.s, q.t1, q.t2);
        });
        const int sample = 2000;
        double lin = median3([&] { s2 = 0; }, [&] {
            for (int i = 0; i < sample; ++i) s2 += countLinear(ix, qs[i].s, qs[i].t1, qs[i].t2);
        });
        for (int i = 0; i < sample; ++i) s3 += countBinary(ix, qs[i].s, qs[i].t1, qs[i].t2);
        printf("QUERY|%zu|%.2f|%.2f|%.2f|%s|%lld\n", n, build, bin, lin * 100000 / sample,
               s2 == s3 ? "yes" : "NO", s1);
        vector<uint32_t> a, b;
        double ds = median3([&] {}, [&] { a = suspiciousSort(m); });
        double dh = median3([&] {}, [&] { b = suspiciousHash(m); });
        printf("DUP|%zu|%.2f|%.2f|%zu|%s\n", n, ds, dh, a.size(), a == b ? "yes" : "NO");
    }
}
void full(mt19937& rng) {
    auto logs = makeLogs(2000000, 16, rng);
    int faulty = uniform_int_distribution<int>(0, 15)(rng);
    shuffleLog(logs[faulty], rng);
    auto qs = makeQueries(100000, 16, rng);
    Log merged; vector<uint32_t> bad; long long sum = 0;
    double a = timeMs([&] { for (auto& l : logs) repairLog(l); });
    double b = timeMs([&] { merged = mergeDC(logs, 0, 16); });
    double c = timeMs([&] { bad = suspiciousSort(merged); });
    double d = timeMs([&] {
        Index ix = buildIndex(merged);
        for (auto& q : qs) sum += countBinary(ix, q.s, q.t1, q.t2);
    });
    printf("FULL|%d|%.1f|%.1f|%.1f|%.1f|%zu|%lld|%.1f\n", faulty + 1, a, b, c, d,
           bad.size(), sum, peakKB() / 1024.0);
}

int main(int argc, char** argv) {
    mt19937 rng(S);                       // the one and only generator
    cout << "Seed S = " << S << endl;
    string mode = argc > 1 ? argv[1] : "test";
    if (mode == "run" && argc > 2) return runFile(argv[2]);
    if (mode == "test") tests(rng);
    else if (mode == "bench") { benchMerge(rng); benchSort(rng); benchQuery(rng); }
    else if (mode == "full") full(rng);
    else cout << "Usage: metro test | bench | full | run input.txt\n";
    return 0;
}

// Test-only hls::stream: read_nb() fails at random with probability g_stall_p (DMA bubbles).
#pragma once
#include <deque>
#include <cstdio>
#include <cstdlib>
extern double g_stall_p;
namespace hls {
template <typename T> class stream {
    std::deque<T> q;
public:
    bool empty() const { return q.empty(); }
    bool full() const { return false; }
    void write(const T &v) { q.push_back(v); }
    T read() { if (q.empty()) { fprintf(stderr, "ERROR: blocking read on empty stream\n"); exit(3); } T v = q.front(); q.pop_front(); return v; }
    bool read_nb(T &v) {
        if (q.empty()) return false;
        if (g_stall_p > 0 && (rand() / (double) RAND_MAX) < g_stall_p) return false;
        v = q.front(); q.pop_front(); return true;
    }
    size_t size() const { return q.size(); }
};
}

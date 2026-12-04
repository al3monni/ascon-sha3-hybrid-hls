// Test-only hls::stream (cloud / g++):
//   read_nb()  fails at random with probability g_stall_p (DMA bubbles on the input)
//   write_nb() fails at random with probability g_bp_p    (back-pressure on the output, B-15)
#pragma once
#include <deque>
#include <cstdio>
#include <cstdlib>
extern double g_stall_p;
extern double g_bp_p;
namespace hls {
template <typename T> class stream {
    std::deque<T> q;
public:
    bool empty() const { return q.empty(); }
    bool full() const { return false; }
    void write(const T &v) { q.push_back(v); }
    bool write_nb(const T &v) {
        if (g_bp_p > 0 && (rand() / (double) RAND_MAX) < g_bp_p) return false;
        q.push_back(v); return true;
    }
    T read() { if (q.empty()) { fprintf(stderr, "ERROR: blocking read on empty stream\n"); exit(3); } T v = q.front(); q.pop_front(); return v; }
    bool read_nb(T &v) {
        if (q.empty()) return false;
        if (g_stall_p > 0 && (rand() / (double) RAND_MAX) < g_stall_p) return false;
        v = q.front(); q.pop_front(); return true;
    }
    size_t size() const { return q.size(); }
};
}

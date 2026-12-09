#include "solver.h"

static uint32_t g_stride;

static int all_present(int n)
{
    int i, ok = 1;
    cache_flush();
    for (i = 0; i < n; i++)
        cache_load((uint32_t)i * g_stride);
    for (i = 0; i < n; i++)
        if (!cache_load((uint32_t)i * g_stride))
            ok = 0;
    return ok;
}

static int same_set(int b, int k, int E)
{
    int i, miss = 0;
    cache_flush();
    for (i = 0; i < E; i++)
        cache_load((uint32_t)i * g_stride);
    cache_load(1u << (b + k));
    for (i = 0; i < E; i++)
        if (!cache_load((uint32_t)i * g_stride))
            miss = 1;
    return miss;
}

void solve(void)
{
    static const int cand[9] = {1, 2, 3, 4, 5, 6, 8, 12, 16};
    int b = 0, s = 9, E = 1, policy = POLICY_LRU, wa = 1;
    int i, k, t, hits;

    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    g_stride = 1u << (b + 10);

    for (k = 0; k < 9; k++) {
        if (all_present(cand[k]))
            E = cand[k];
        else
            break;
    }

    for (k = 1; k <= 9; k++) {
        if (same_set(b, k, E)) {
            s = k;
            break;
        }
    }

    if (E >= 2) {
        hits = 0;
        for (t = 0; t < 12; t++) {
            cache_flush();
            for (i = 0; i < E; i++)
                cache_load((uint32_t)i * g_stride);
            cache_load(0);
            cache_load((uint32_t)E * g_stride);
            if (cache_load(0))
                hits++;
        }
        if (hits == 12)
            policy = POLICY_LRU;
        else if (hits == 0)
            policy = POLICY_FIFO;
        else
            policy = POLICY_RANDOM;
    }

    cache_flush();
    cache_store(0);
    wa = cache_load(0) ? 1 : 0;

    report(b, s, E, policy, wa);
}

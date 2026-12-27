#include "validator.h"
#include <stdio.h>
#include <stdlib.h>

static void set_err(char *buf, size_t size, const char *msg) {
    if (buf && size > 0) {
        snprintf(buf, size, "%s", msg);
    }
}

static int find_job_index(const DagConfig *cfg, int id) {
    for (size_t i = 0; i < cfg->jobs_count; ++i) {
        if (cfg->jobs[i].id == id) {
            return (int)i;
        }
    }
    return -1;
}

static int dfs_cycle(size_t u, size_t n, const int *adj, int *state) {
    state[u] = 1;
    for (size_t v = 0; v < n; ++v) {
        if (!adj[u * n + v]) {
            continue;
        }
        if (state[v] == 1) {
            return 1;
        }
        if (state[v] == 0 && dfs_cycle(v, n, adj, state)) {
            return 1;
        }
    }
    state[u] = 2;
    return 0;
}

static void dfs_undirected(size_t u, size_t n, const int *adj, int *visited) {
    visited[u] = 1;
    for (size_t v = 0; v < n; ++v) {
        if (visited[v]) {
            continue;
        }
        if (adj[u * n + v] || adj[v * n + u]) {
            dfs_undirected(v, n, adj, visited);
        }
    }
}

int dag_validate(const DagConfig *cfg, char *err_buf, size_t err_size) {
    size_t n = cfg->jobs_count;
    int *adj = (int *)calloc(n * n, sizeof(int));
    int *in_deg = (int *)calloc(n, sizeof(int));
    int *out_deg = (int *)calloc(n, sizeof(int));
    if (!adj || !in_deg || !out_deg) {
        free(adj);
        free(in_deg);
        free(out_deg);
        set_err(err_buf, err_size, "out of memory during validation");
        return -1;
    }

    for (size_t v = 0; v < n; ++v) {
        const Job *job = &cfg->jobs[v];
        for (size_t d = 0; d < job->deps_count; ++d) {
            int u = find_job_index(cfg, job->deps[d]);
            if (u < 0) {
                free(adj);
                free(in_deg);
                free(out_deg);
                set_err(err_buf, err_size, "unknown dependency id");
                return -1;
            }
            size_t su = (size_t)u;
            if (!adj[su * n + v]) {
                adj[su * n + v] = 1;
                out_deg[su]++;
                in_deg[v]++;
            }
        }
    }

    int has_start = 0;
    int has_end = 0;
    for (size_t i = 0; i < n; ++i) {
        if (in_deg[i] == 0) {
            has_start = 1;
        }
        if (out_deg[i] == 0) {
            has_end = 1;
        }
    }
    if (!has_start || !has_end) {
        free(adj);
        free(in_deg);
        free(out_deg);
        set_err(err_buf, err_size, "DAG must have start and end jobs");
        return -1;
    }

    int *visited = (int *)calloc(n, sizeof(int));
    if (!visited) {
        free(adj);
        free(in_deg);
        free(out_deg);
        set_err(err_buf, err_size, "out of memory during connectivity check");
        return -1;
    }
    dfs_undirected(0, n, adj, visited);
    for (size_t i = 0; i < n; ++i) {
        if (!visited[i]) {
            free(visited);
            free(adj);
            free(in_deg);
            free(out_deg);
            set_err(err_buf, err_size, "DAG is not weakly connected");
            return -1;
        }
    }
    free(visited);

    int *state = (int *)calloc(n, sizeof(int));
    if (!state) {
        free(adj);
        free(in_deg);
        free(out_deg);
        set_err(err_buf, err_size, "out of memory during cycle check");
        return -1;
    }
    for (size_t i = 0; i < n; ++i) {
        if (state[i] == 0 && dfs_cycle(i, n, adj, state)) {
            free(state);
            free(adj);
            free(in_deg);
            free(out_deg);
            set_err(err_buf, err_size, "cycle detected in DAG");
            return -1;
        }
    }
    free(state);
    free(adj);
    free(in_deg);
    free(out_deg);
    return 0;
}

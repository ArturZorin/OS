#include "scheduler.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

typedef enum {
    JOB_PENDING = 0,
    JOB_RUNNING,
    JOB_DONE,
    JOB_FAILED,
    JOB_CANCELLED
} JobState;

typedef struct {
    const DagConfig *cfg;
    size_t index;
    JobState *states;
    int *remaining_deps;
    bool *cancel_flag;
    size_t *active_jobs;
    size_t *completed_jobs;
    CRITICAL_SECTION *cs;
    CONDITION_VARIABLE *cv;
} WorkerArgs;

static void sleep_interruptible_ms(int total_ms, const bool *cancel_flag, CRITICAL_SECTION *cs) {
    int elapsed = 0;
    while (elapsed < total_ms) {
        EnterCriticalSection(cs);
        bool cancelled = *cancel_flag;
        LeaveCriticalSection(cs);
        if (cancelled) {
            return;
        }
        int step = (total_ms - elapsed < 50) ? (total_ms - elapsed) : 50;
        Sleep((DWORD)step);
        elapsed += step;
    }
}

static void unlock_children(const DagConfig *cfg, int parent_id, int *remaining_deps) {
    for (size_t v = 0; v < cfg->jobs_count; ++v) {
        const Job *child = &cfg->jobs[v];
        for (size_t d = 0; d < child->deps_count; ++d) {
            if (child->deps[d] == parent_id) {
                remaining_deps[v]--;
            }
        }
    }
}

static DWORD WINAPI job_worker(LPVOID arg) {
    WorkerArgs *w = (WorkerArgs *)arg;
    const Job *job = &w->cfg->jobs[w->index];

    printf("[START] job %d\n", job->id);
    fflush(stdout);

    sleep_interruptible_ms(job->duration_ms, w->cancel_flag, w->cs);

    EnterCriticalSection(w->cs);
    if (*w->cancel_flag) {
        w->states[w->index] = JOB_CANCELLED;
        printf("[CANCEL] job %d\n", job->id);
    } else if (job->should_fail) {
        w->states[w->index] = JOB_FAILED;
        *w->cancel_flag = true;
        printf("[FAIL] job %d\n", job->id);
    } else {
        w->states[w->index] = JOB_DONE;
        (*w->completed_jobs)++;
        unlock_children(w->cfg, job->id, w->remaining_deps);
        printf("[DONE] job %d\n", job->id);
    }
    (*w->active_jobs)--;
    WakeAllConditionVariable(w->cv);
    LeaveCriticalSection(w->cs);

    free(w);
    return 0;
}

int scheduler_run(const DagConfig *cfg) {
    size_t n = cfg->jobs_count;
    JobState *states = (JobState *)calloc(n, sizeof(JobState));
    int *remaining_deps = (int *)calloc(n, sizeof(int));
    HANDLE *threads = (HANDLE *)calloc(n, sizeof(HANDLE));
    size_t thread_count = 0;

    if (!states || !remaining_deps || !threads) {
        free(states);
        free(remaining_deps);
        free(threads);
        return -1;
    }

    for (size_t i = 0; i < n; ++i) {
        remaining_deps[i] = (int)cfg->jobs[i].deps_count;
    }

    CRITICAL_SECTION cs;
    CONDITION_VARIABLE cv;
    InitializeCriticalSection(&cs);
    InitializeConditionVariable(&cv);

    bool cancel_flag = false;
    size_t active_jobs = 0;
    size_t completed_jobs = 0;
    int max_parallel = cfg->max_parallel;

    while (true) {
        EnterCriticalSection(&cs);
        for (size_t i = 0; i < n && !cancel_flag && (int)active_jobs < max_parallel; ++i) {
            if (states[i] == JOB_PENDING && remaining_deps[i] == 0) {
                WorkerArgs *w = (WorkerArgs *)malloc(sizeof(*w));
                if (!w) {
                    states[i] = JOB_FAILED;
                    cancel_flag = true;
                    break;
                }
                w->cfg = cfg;
                w->index = i;
                w->states = states;
                w->remaining_deps = remaining_deps;
                w->cancel_flag = &cancel_flag;
                w->active_jobs = &active_jobs;
                w->completed_jobs = &completed_jobs;
                w->cs = &cs;
                w->cv = &cv;

                states[i] = JOB_RUNNING;
                active_jobs++;

                HANDLE h = CreateThread(NULL, 0, job_worker, w, 0, NULL);
                if (!h) {
                    states[i] = JOB_FAILED;
                    active_jobs--;
                    cancel_flag = true;
                    free(w);
                    break;
                }
                threads[thread_count++] = h;
            }
        }

        bool done = (completed_jobs == n) || (cancel_flag && active_jobs == 0);
        if (done) {
            LeaveCriticalSection(&cs);
            break;
        }

        SleepConditionVariableCS(&cv, &cs, INFINITE);
        LeaveCriticalSection(&cs);
    }

    if (thread_count > 0) {
        WaitForMultipleObjects((DWORD)thread_count, threads, TRUE, INFINITE);
        for (size_t i = 0; i < thread_count; ++i) {
            CloseHandle(threads[i]);
        }
    }

    DeleteCriticalSection(&cs);

    int rc = cancel_flag ? -1 : 0;
    free(states);
    free(remaining_deps);
    free(threads);
    return rc;
}

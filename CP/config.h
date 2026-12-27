#ifndef DAG_CONFIG_H
#define DAG_CONFIG_H

typedef struct {
    int id;
    int *deps;
    size_t deps_count;
    int duration_ms;
    bool should_fail;
} Job;

typedef struct {
    int max_parallel;
    Job *jobs;
    size_t jobs_count;
} DagConfig;

int config_load_from_file(const char *path, DagConfig *out_cfg, char *err_buf, size_t err_size);
void config_free(DagConfig *config);

#endif

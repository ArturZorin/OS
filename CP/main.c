#include "config.h"
#include "validator.h"
#include "scheduler.h"
#include <stdio.h>

static int run_one_file(const char *path) {
    printf("Testing: %s\n", path);
    DagConfig cfg;
    char err[256];
    if (config_load_from_file(path, &cfg, err, sizeof(err)) != 0) {
        printf("[CONFIG ERROR] %s\n", err);
        return -1;
    }
    printf("Loaded OK: max_parallel=%d, jobs=%zu\n", cfg.max_parallel, cfg.jobs_count);

    if (dag_validate(&cfg, err, sizeof(err)) != 0) {
        printf("[VALIDATION ERROR] %s\n", err);
        config_free(&cfg);
        return -1;
    }
    printf("Validation OK. Running scheduler...\n");

    int rc = scheduler_run(&cfg);
    if (rc == 0) {
        printf("[RESULT] DAG finished successfully!\n");
    } else {
        printf("[RESULT] DAG aborted due to job error.\n");
    }
    config_free(&cfg);
    return rc;
}

int main(int argc, char **argv) {

    if (argc >= 2) {
        if (run_one_file(argv[1]) == 0) {
            return 0;
        } else {
            return 1;
        }
    }


    run_one_file("test/cycle_dag.json");
    run_one_file("test/disconnected_dag.json");
    run_one_file("test/no_end_dag.json");
    run_one_file("test/fail_job_dag.json");
    run_one_file("test/valid_dag.json");

    return 0;
}

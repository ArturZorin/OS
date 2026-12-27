#include "config.h"
#include "cJSON.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void set_err(char *buf, size_t size, const char *msg) {
    if (buf && size > 0) {
        snprintf(buf, size, "%s", msg);
    }
}

static char *read_entire_file(const char *path, char *err_buf, size_t err_size) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        set_err(err_buf, err_size, "failed to open config file");
        return NULL;
    }

    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        set_err(err_buf, err_size, "fseek failed");
        return NULL;
    }
    
    long len = ftell(f);
    if (len <= 0) {
        fclose(f);
        set_err(err_buf, err_size, "config file is empty or unreadable");
        return NULL;
    }
    rewind(f);

    char *data = (char *)malloc((size_t)len + 1);
    if (!data) {
        fclose(f);
        set_err(err_buf, err_size, "out of memory reading config");
        return NULL;
    }

    size_t read_n = fread(data, 1, (size_t)len, f);
    fclose(f);
    if (read_n != (size_t)len) {
        free(data);
        set_err(err_buf, err_size, "short read on config file");
        return NULL;
    }
    data[len] = '\0';
    return data;
}

int config_load_from_file(const char *path, DagConfig *out_cfg, char *err_buf, size_t err_size) {
    memset(out_cfg, 0, sizeof(*out_cfg));
    char *raw = read_entire_file(path, err_buf, err_size);
    if (!raw) {
        return -1;
    }

    cJSON *root = cJSON_Parse(raw);
    free(raw);
    if (!root) {
        set_err(err_buf, err_size, "invalid JSON syntax");
        return -1;
    }

    cJSON *max_p = cJSON_GetObjectItemCaseSensitive(root, "max_parallel");
    if (!cJSON_IsNumber(max_p) || max_p->valueint <= 0) {
        cJSON_Delete(root);
        set_err(err_buf, err_size, "max_parallel should be > 0");
        return -1;
    }
    out_cfg->max_parallel = max_p->valueint;

    cJSON *jobs_arr = cJSON_GetObjectItemCaseSensitive(root, "jobs");
    if (!cJSON_IsArray(jobs_arr)) {
        cJSON_Delete(root);
        set_err(err_buf, err_size, "jobs must be array");
        return -1;
    }

    int count = cJSON_GetArraySize(jobs_arr);
    if (count <= 0) {
        cJSON_Delete(root);
        set_err(err_buf, err_size, "jobs array must be > 0");
        return -1;
    }

    out_cfg->jobs_count = (size_t)count;
    out_cfg->jobs = (Job *)calloc(out_cfg->jobs_count, sizeof(Job));
    if (!out_cfg->jobs) {
        cJSON_Delete(root);
        set_err(err_buf, err_size, "out of memory for jobs");
        return -1;
    }

    for (int i = 0; i < count; ++i) {
        cJSON *item = cJSON_GetArrayItem(jobs_arr, i);
        Job *job = &out_cfg->jobs[i];

        cJSON *id = cJSON_GetObjectItemCaseSensitive(item, "id");
        if (!cJSON_IsNumber(id)) {
            config_free(out_cfg);
            cJSON_Delete(root);
            set_err(err_buf, err_size, "job id must be a number");
            return -1;
        }
        job->id = id->valueint;

        cJSON *deps = cJSON_GetObjectItemCaseSensitive(item, "deps");
        if (!cJSON_IsArray(deps)) {
            config_free(out_cfg);
            cJSON_Delete(root);
            set_err(err_buf, err_size, "job deps must be an array");
            return -1;
        }

        int deps_n = cJSON_GetArraySize(deps);
        if (deps_n > 0) {
            job->deps_count = (size_t)deps_n;
            job->deps = (int *)malloc(job->deps_count * sizeof(int));
            if (!job->deps) {
                config_free(out_cfg);
                cJSON_Delete(root);
                set_err(err_buf, err_size, "out of memory for deps");
                return -1;
            }
            for (int d = 0; d < deps_n; ++d) {
                cJSON *dep_item = cJSON_GetArrayItem(deps, d);
                if (!cJSON_IsNumber(dep_item)) {
                    config_free(out_cfg);
                    cJSON_Delete(root);
                    set_err(err_buf, err_size, "dep id must be a number");
                    return -1;
                }
                job->deps[d] = dep_item->valueint;
            }
        }

        cJSON *dur = cJSON_GetObjectItemCaseSensitive(item, "duration_ms");
        job->duration_ms = cJSON_IsNumber(dur) ? dur->valueint : 0;

        cJSON *fail = cJSON_GetObjectItemCaseSensitive(item, "should_fail");
        job->should_fail = cJSON_IsBool(fail) ? cJSON_IsTrue(fail) : false;
    }

    cJSON_Delete(root);
    return 0;
}

void config_free(DagConfig *cfg) {
    if (!cfg || !cfg->jobs) {
        return;
    }
    for (size_t i = 0; i < cfg->jobs_count; ++i) {
        free(cfg->jobs[i].deps);
    }
    free(cfg->jobs);
    cfg->jobs = NULL;
    cfg->jobs_count = 0;
    cfg->max_parallel = 0;
}

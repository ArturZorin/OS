#ifndef DAG_VALIDATOR_H
#define DAG_VALIDATOR_H

#include "config.h"

int dag_validate(const DagConfig *cfg, char *err_buf, size_t err_size);

#endif

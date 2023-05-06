#ifndef EXEC_H
#define EXEC_H

#include "parser.h"

int run_pipeline(pipeline_t *p, int last_status, int *should_exit);

#endif

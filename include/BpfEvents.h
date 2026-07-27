#pragma once

#ifndef TASK_COMM_LEN
#define TASK_COMM_LEN 16
#endif

struct event_t {
    unsigned int pid;
    char comm[TASK_COMM_LEN];
};

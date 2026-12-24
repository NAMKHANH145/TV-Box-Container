/* cgroup_v2.h — cgroup v2 abstraction (API v2 only, no v1) */
#pragma once
#include "common.h"

/* Create cgroup v2 directory, enable controllers, apply limits.
 * Returns 0 on success, -1 on error (errno set). */
int cgroup_v2_create(const struct cgroup_v2_cfg *cfg, char *cgdir, size_t cgdir_len);

/* Apply optional memory.high / cpu.weight (P3.5). */
int cgroup_v2_set_high(const char *cgdir, long memory_high);
int cgroup_v2_set_weight(const char *cgdir, long cpu_weight);

/* Attach a PID to the cgroup (write to cgroup.procs). */
int cgroup_v2_attach(const char *cgdir, pid_t pid);

/* Kill all processes in cgroup (cgroup.kill if available, fallback to SIGKILL). */
void cgroup_v2_kill(const char *cgdir);

/* Cleanup: remove .oldroot and cgroup directory (with retry). */
void cgroup_v2_cleanup(const struct cgroup_v2_cfg *cfg, const char *cgdir);

/* Check if cgroup is empty (no PIDs). Returns 1 if empty, 0 if not, -1 on error. */
int cgroup_v2_empty(const char *cgdir);

/* Legacy wrappers for backward compatibility (call the new functions). */
void cgroup_setup(struct cfg *c, char *cgdir);
void cgroup_attach(const char *cgdir, pid_t pid);
void cgroup_cleanup(struct cfg *c, const char *cgdir);
void cgroup_kill(const char *cgdir);
int cgroup_empty(const char *cgdir);
#ifndef COMMON_H
#define COMMON_H

#include <stdint.h>
#include <time.h>
#include <semaphore.h>
#include "monitor.h"

/* Group 5 scenario constants */
#define GROUP_ID            5
#define MAX_STUDENTS        256
#define MAX_COURSES         64
#define BUNDLE_SIZE         3

#define DEFAULT_STUDENTS    32
#define DEFAULT_COURSES     20
#define DEFAULT_CAPACITY    40
#define DEFAULT_HOT         0.3
#define DEFAULT_DB_US       10
#define DEFAULT_SEED        325
#define DEFAULT_SECONDS     2
#define DEFAULT_ITEMS       0
#define DEFAULT_TIMEOUT_SEC 3
#define AUDIT_INTERVAL_MS   50

/* IPC object names (Section 2.2) */
#define SHM_NAME            "/cse325_g5_shm"
#define AUDIT_FIFO_PATH     "/tmp/cse325_g5_audit"
#define AUDIT_LOG_PATH      "audit.txt"

typedef enum {
    MODE_NOSYNC = 0,
    MODE_GLOBAL,
    MODE_PERCOURSE,
    MODE_ATOMIC_BAD,
    MODE_ATOMIC,
    MODE_MONITOR
} SyncMode;

typedef struct {
    SyncMode mode;
    int students;
    int courses;
    int capacity;
    double hot;
    int db_us;
    int seconds;
    long items;
    unsigned int seed;
    int verbose;
    int timeout_sec;
    char csv_path[256];
    char experiment[32];
    char param_name[32];
    char param_value[32];
    int run_id;
} Config;

typedef struct {
    long ops_completed;
    long seats_taken;
    long seats_dropped;
    long rejected_attempts;
    unsigned long long total_wait_ns;
    unsigned long long max_wait_ns;
    unsigned long long sem_ops;
} StudentStats;

/*
 * Shared-memory layout allocated via shm_open() + mmap() before fork().
 * All synchronization primitives used across processes reside here.
 */
typedef struct {
    int num_students;
    int num_courses;

    /* IPC handles and synchronization primitives */
    int sem_set_id;                  /* System V semaphore set (C sems) */
    sem_t global_lock;               /* POSIX unnamed semaphore (global) */
    monitor_t reg_monitor;           /* Hoare monitor (monitor mode) */
    cond_t seat_free[MAX_COURSES];   /* Optional bonus FIFO waiting list */

    /* Course state */
    int cap[MAX_COURSES];
    int enrolled[MAX_COURSES];
    long section_rejected[MAX_COURSES];
    uint8_t roster[MAX_COURSES][MAX_STUDENTS];

    /* Optional bonus FIFO waiting queue per course */
    int wait_queue[MAX_COURSES][MAX_STUDENTS];
    int wq_head[MAX_COURSES];
    int wq_tail[MAX_COURSES];
    int wq_count[MAX_COURSES];

    /* Coordination & audit flags */
    int stop_flag;
    int deadlock_detected;
    long auditor_checks;
    long auditor_failures;
    long items_done;

    /* Per-student statistics */
    StudentStats stats[MAX_STUDENTS];
} SharedData;

typedef struct {
    double elapsed_s;
    long ops;
    double throughput_ops_s;
    double avg_wait_ms;
    double max_wait_ms;
    long over_enrolled;
    long roster_mismatch;
    long partial_bundles;
    long seats_conserved_diff;
    long rejected;
    long deadlocks;
    long auditor_failures;
    long violations;
    double sem_ops_per_op;
} RunResult;

/* ipc.c: IPC lifecycle, signal cleanup, and semaphore wrappers */
SharedData *ipc_create(const Config *cfg, int *shm_fd_out);
void ipc_destroy(SharedData *shm, int shm_fd, int is_parent);
void ipc_install_signal_handlers(void);
int ipc_should_terminate(void);
void ipc_set_terminate(void);

int ipc_sysv_lock(int semid, int course_idx);
int ipc_sysv_unlock(int semid, int course_idx);
int ipc_sysv_lock_all(int semid, int num_courses);
int ipc_sysv_unlock_all(int semid, int num_courses);
int ipc_posix_wait(sem_t *sem);
int ipc_posix_post(sem_t *sem);

/* stats.c: mode helpers, timing, invariant CHECKs, summary, CSV */
const char *mode_to_str(SyncMode m);
int str_to_mode(const char *s, SyncMode *out);

void stats_now(struct timespec *ts);
double stats_elapsed_sec(const struct timespec *start, const struct timespec *end);
unsigned long long stats_elapsed_ns(const struct timespec *start, const struct timespec *end);
void stats_sleep_us(long us);

void stats_evaluate(const SharedData *shm, const Config *cfg, double elapsed_s, RunResult *out);
int stats_print_checks(const SharedData *shm, const Config *cfg, const RunResult *res);
void stats_print_summary(const SharedData *shm, const Config *cfg, const RunResult *res);
int stats_write_csv(const Config *cfg, const RunResult *res);

/* student.c (Teammate 2 & Teammate 3) */
int student_run(SharedData *shm, const Config *cfg, int student_id);

/* auditor.c (Teammate 3) */
int auditor_run(SharedData *shm, const Config *cfg);

#endif /* COMMON_H */

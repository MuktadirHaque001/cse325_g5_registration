#include "common.h"

/*
 * Student worker process entry point.
 *
 * TODO(Teammate 2): Implement bundle picking (3 distinct sections; each pick
 * chooses popular section 0 with probability cfg->hot, else uniform in [1, C-1]
 * using rand_r(&seed) seeded from cfg->seed + student_id), 5% drop behavior,
 * simulated DB delay stats_sleep_us(cfg->db_us), wait-time measurement via
 * stats_now()/stats_elapsed_ns(), and semaphore-based modes:
 *   - MODE_NOSYNC:     no locks, DB delay inside check-then-act
 *   - MODE_GLOBAL:     ipc_posix_wait(&shm->global_lock) / ipc_posix_post(...)
 *   - MODE_PERCOURSE:  ipc_sysv_lock/unlock per section individually
 *   - MODE_ATOMIC_BAD: lock 3 sections in student's picked order (deadlock demo)
 *   - MODE_ATOMIC:     sort 3 sections ascending, lock in order, rollback if any full
 *
 * TODO(Teammate 3): Implement MODE_MONITOR inside register_bundle() and drop()
 * using ONLY mon_enter/mon_leave/cond_wait/cond_signal from include/monitor.h
 * (no direct sem_wait/sem_post calls). Optionally add the Bonus FIFO waiting
 * list on shm->seat_free[c].
 *
 * Before returning, save mon_get_sem_ops() into shm->stats[student_id].sem_ops.
 */
int student_run(SharedData *shm, const Config *cfg, int student_id) {
    (void)shm;
    (void)cfg;
    (void)student_id;
    return 0;
}

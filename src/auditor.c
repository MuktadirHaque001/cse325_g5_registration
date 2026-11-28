#include "common.h"

/*
 * Auditor worker process entry point.
 *
 * TODO(Teammate 3):
 *   1. Open AUDIT_FIFO_PATH for writing (after Registrar opens read end or O_WRONLY).
 *   2. Loop every AUDIT_INTERVAL_MS (50 ms) while !shm->stop_flag && !ipc_should_terminate():
 *      - Acquire consistent snapshot locks matching cfg->mode:
 *          * MODE_NOSYNC:     read without locks (or note unlocked read)
 *          * MODE_GLOBAL:     ipc_posix_wait(&shm->global_lock) ... post
 *          * MODE_PERCOURSE / MODE_ATOMIC / MODE_ATOMIC_BAD:
 *            ipc_sysv_lock_all(...) ... ipc_sysv_unlock_all(...)
 *            (be careful with MODE_ATOMIC_BAD so auditor doesn't block exit on deadlock)
 *          * MODE_MONITOR:    audit() procedure using mon_enter(&shm->reg_monitor) / mon_leave
 *      - Verify invariants S1 (enrolled[c] <= cap[c]), S2 (enrolled[c] == roster count),
 *        and S3 (for atomic/monitor modes, no student has count % 3 != 0).
 *      - Update shm->auditor_checks and shm->auditor_failures.
 *      - Write one formatted summary line per check to AUDIT_FIFO_PATH.
 *   3. Flush/close FIFO and return 0.
 */
int auditor_run(SharedData *shm, const Config *cfg) {
    (void)shm;
    (void)cfg;
    return 0;
}

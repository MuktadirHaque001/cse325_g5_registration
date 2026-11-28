#include "common.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/mman.h>
#include <sys/sem.h>
#include <sys/stat.h>
#include <unistd.h>

/* Portable union for System V semctl() */
union cse325_semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

static volatile sig_atomic_t g_terminate = 0;

static void handle_term_signal(int sig) {
    (void)sig;
    g_terminate = 1;
}

void ipc_install_signal_handlers(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_term_signal;
    sigemptyset(&sa.sa_mask);
    /* Intentionally omit SA_RESTART so blocking syscalls wake with EINTR */
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGALRM, &sa, NULL);
}

int ipc_should_terminate(void) {
    return g_terminate != 0;
}

void ipc_set_terminate(void) {
    g_terminate = 1;
}

SharedData *ipc_create(const Config *cfg, int *shm_fd_out) {
    if (!cfg || !shm_fd_out) {
        return NULL;
    }

    /* Clean up any stale IPC objects from a previously killed run */
    shm_unlink(SHM_NAME);
    unlink(AUDIT_FIFO_PATH);

    int fd = shm_open(SHM_NAME, O_CREAT | O_EXCL | O_RDWR, 0600);
    if (fd == -1) {
        perror("shm_open");
        return NULL;
    }

    if (ftruncate(fd, (off_t)sizeof(SharedData)) == -1) {
        perror("ftruncate");
        close(fd);
        shm_unlink(SHM_NAME);
        return NULL;
    }

    SharedData *shm = mmap(NULL, sizeof(SharedData), PROT_READ | PROT_WRITE,
                           MAP_SHARED, fd, 0);
    if (shm == MAP_FAILED) {
        perror("mmap");
        close(fd);
        shm_unlink(SHM_NAME);
        return NULL;
    }

    memset(shm, 0, sizeof(SharedData));
    shm->num_students = cfg->students;
    shm->num_courses  = cfg->courses;
    shm->sem_set_id   = -1;

    for (int c = 0; c < cfg->courses; c++) {
        shm->cap[c] = cfg->capacity;
        cond_init(&shm->seat_free[c]);
    }

    if (sem_init(&shm->global_lock, 1, 1) == -1) {
        perror("sem_init(global_lock)");
        munmap(shm, sizeof(SharedData));
        close(fd);
        shm_unlink(SHM_NAME);
        return NULL;
    }

    mon_init(&shm->reg_monitor);

    /* Create and initialize System V semaphore set (1 semaphore per section) */
    int semid = semget(IPC_PRIVATE, cfg->courses, IPC_CREAT | 0600);
    if (semid == -1) {
        perror("semget");
        mon_destroy(&shm->reg_monitor);
        sem_destroy(&shm->global_lock);
        munmap(shm, sizeof(SharedData));
        close(fd);
        shm_unlink(SHM_NAME);
        return NULL;
    }

    union cse325_semun arg;
    arg.val = 1;
    for (int i = 0; i < cfg->courses; i++) {
        if (semctl(semid, i, SETVAL, arg) == -1) {
            perror("semctl(SETVAL)");
            semctl(semid, 0, IPC_RMID);
            mon_destroy(&shm->reg_monitor);
            sem_destroy(&shm->global_lock);
            munmap(shm, sizeof(SharedData));
            close(fd);
            shm_unlink(SHM_NAME);
            return NULL;
        }
    }
    shm->sem_set_id = semid;

    /* Create named FIFO for Auditor -> Registrar lines */
    if (mkfifo(AUDIT_FIFO_PATH, 0666) == -1) {
        perror("mkfifo");
        semctl(semid, 0, IPC_RMID);
        mon_destroy(&shm->reg_monitor);
        sem_destroy(&shm->global_lock);
        munmap(shm, sizeof(SharedData));
        close(fd);
        shm_unlink(SHM_NAME);
        return NULL;
    }

    *shm_fd_out = fd;
    return shm;
}

void ipc_destroy(SharedData *shm, int shm_fd, int is_parent) {
    if (shm && shm != MAP_FAILED) {
        if (is_parent) {
            if (shm->sem_set_id >= 0) {
                if (semctl(shm->sem_set_id, 0, IPC_RMID) == -1) {
                    perror("semctl(IPC_RMID)");
                }
                shm->sem_set_id = -1;
            }
            for (int c = 0; c < shm->num_courses; c++) {
                cond_destroy(&shm->seat_free[c]);
            }
            mon_destroy(&shm->reg_monitor);
            sem_destroy(&shm->global_lock);
        }
        munmap(shm, sizeof(SharedData));
    }

    if (shm_fd >= 0) {
        close(shm_fd);
    }

    if (is_parent) {
        if (shm_unlink(SHM_NAME) == -1 && errno != ENOENT) {
            perror("shm_unlink");
        }
        if (unlink(AUDIT_FIFO_PATH) == -1 && errno != ENOENT) {
            perror("unlink(fifo)");
        }
    }
}

static int sysv_op(int semid, unsigned short idx, short op) {
    struct sembuf sb;
    sb.sem_num = idx;
    sb.sem_op  = op;
    sb.sem_flg = 0;

    while (semop(semid, &sb, 1) == -1) {
        if (errno == EINTR) {
            if (g_terminate) {
                return -1;
            }
            continue;
        }
        return -1;
    }
    mon_add_sem_ops(1);
    return 0;
}

int ipc_sysv_lock(int semid, int course_idx) {
    return sysv_op(semid, (unsigned short)course_idx, -1);
}

int ipc_sysv_unlock(int semid, int course_idx) {
    return sysv_op(semid, (unsigned short)course_idx, 1);
}

int ipc_sysv_lock_all(int semid, int num_courses) {
    for (int i = 0; i < num_courses; i++) {
        if (ipc_sysv_lock(semid, i) == -1) {
            for (int j = i - 1; j >= 0; j--) {
                ipc_sysv_unlock(semid, j);
            }
            return -1;
        }
    }
    return 0;
}

int ipc_sysv_unlock_all(int semid, int num_courses) {
    int rc = 0;
    for (int i = num_courses - 1; i >= 0; i--) {
        if (ipc_sysv_unlock(semid, i) == -1) {
            rc = -1;
        }
    }
    return rc;
}

int ipc_posix_wait(sem_t *sem) {
    while (sem_wait(sem) == -1) {
        if (errno == EINTR) {
            if (g_terminate) {
                return -1;
            }
            continue;
        }
        return -1;
    }
    mon_add_sem_ops(1);
    return 0;
}

int ipc_posix_post(sem_t *sem) {
    if (sem_post(sem) == -1) {
        return -1;
    }
    mon_add_sem_ops(1);
    return 0;
}

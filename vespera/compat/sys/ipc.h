/*
 * Minimal SysV IPC / SHM compatibility shim for VesperaJDK.
 *
 * HotSpot's os_linux.cpp uses SysV SHM exclusively for optional Linux HugeTLB
 * large-page allocations (-XX:+UseSHM). VesperaOS does not implement SysV IPC,
 * so these stubs return -1 / (void*)-1 with ENOSYS, cleanly keeping HugeTLB
 * large pages disabled.
 */
#ifndef VESPERA_COMPAT_SYS_IPC_H
#define VESPERA_COMPAT_SYS_IPC_H

#include <errno.h>
#include <stddef.h>
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef IPC_PRIVATE
#define IPC_PRIVATE ((key_t)0)
#endif
#ifndef IPC_CREAT
#define IPC_CREAT   01000
#endif
#ifndef IPC_EXCL
#define IPC_EXCL    02000
#endif
#ifndef IPC_NOWAIT
#define IPC_NOWAIT  04000
#endif
#ifndef IPC_RMID
#define IPC_RMID    0
#endif
#ifndef IPC_SET
#define IPC_SET     1
#endif
#ifndef IPC_STAT
#define IPC_STAT    2
#endif

#ifndef SHM_R
#define SHM_R       0400
#endif
#ifndef SHM_W
#define SHM_W       0200
#endif
#ifndef SHM_RDONLY
#define SHM_RDONLY  010000
#endif
#ifndef SHM_RND
#define SHM_RND     020000
#endif
#ifndef SHM_REMAP
#define SHM_REMAP   040000
#endif
#ifndef SHM_HUGETLB
#define SHM_HUGETLB 04000
#endif
#ifndef SHMLBA
#define SHMLBA      4096
#endif

struct shmid_ds {
    size_t shm_segsz;
};

static inline int shmget(key_t key, size_t size, int shmflg) {
    (void)key;
    (void)size;
    (void)shmflg;
    errno = ENOSYS;
    return -1;
}

static inline void* shmat(int shmid, const void* shmaddr, int shmflg) {
    (void)shmid;
    (void)shmaddr;
    (void)shmflg;
    errno = ENOSYS;
    return (void*)-1;
}

static inline int shmdt(const void* shmaddr) {
    (void)shmaddr;
    errno = ENOSYS;
    return -1;
}

static inline int shmctl(int shmid, int cmd, struct shmid_ds* buf) {
    (void)shmid;
    (void)cmd;
    (void)buf;
    errno = ENOSYS;
    return -1;
}

#ifdef __cplusplus
}
#endif

#endif /* VESPERA_COMPAT_SYS_IPC_H */

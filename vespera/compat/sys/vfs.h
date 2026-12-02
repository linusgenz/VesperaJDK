/*
 * Minimal Linux <sys/vfs.h> compatibility shim for VesperaJDK.
 *
 * VesperaOS does not expose Linux cgroups or the legacy statfs() syscall.
 * Returning -1 with ENOSYS causes HotSpot's CgroupSubsystemFactory to cleanly
 * disable container/cgroup detection.
 */
#ifndef VESPERA_COMPAT_SYS_VFS_H
#define VESPERA_COMPAT_SYS_VFS_H

#include <errno.h>
#include <stdint.h>
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int __val[2];
} fsid_t;

struct statfs {
    unsigned long f_type;
    unsigned long f_bsize;
    fsblkcnt_t    f_blocks;
    fsblkcnt_t    f_bfree;
    fsblkcnt_t    f_bavail;
    fsfilcnt_t    f_files;
    fsfilcnt_t    f_ffree;
    fsid_t        f_fsid;
    unsigned long f_namelen;
    unsigned long f_frsize;
    unsigned long f_flags;
    unsigned long f_spare[4];
};

static inline int statfs(const char* path, struct statfs* buf) {
    (void)path;
    (void)buf;
    errno = ENOSYS;
    return -1;
}

static inline int fstatfs(int fd, struct statfs* buf) {
    (void)fd;
    (void)buf;
    errno = ENOSYS;
    return -1;
}

#ifdef __cplusplus
}
#endif

#endif /* VESPERA_COMPAT_SYS_VFS_H */

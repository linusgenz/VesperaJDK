#ifndef _VESPERA_COMPAT_SYS_SENDFILE_H
#define _VESPERA_COMPAT_SYS_SENDFILE_H

#include <errno.h>
#include <stddef.h>
#include <sys/types.h>

static inline ssize_t sendfile(int out_fd, int in_fd, off_t *offset, size_t count) {
    (void)out_fd;
    (void)in_fd;
    (void)offset;
    (void)count;
    errno = ENOSYS;
    return -1;
}

static inline ssize_t sendfile64(int out_fd, int in_fd, off64_t *offset, size_t count) {
    (void)out_fd;
    (void)in_fd;
    (void)offset;
    (void)count;
    errno = ENOSYS;
    return -1;
}

#endif /* _VESPERA_COMPAT_SYS_SENDFILE_H */

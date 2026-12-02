#ifndef _VESPERA_COMPAT_MNTENT_H
#define _VESPERA_COMPAT_MNTENT_H

#include <errno.h>
#include <stdio.h>

struct mntent {
    char *mnt_fsname;
    char *mnt_dir;
    char *mnt_type;
    char *mnt_opts;
    int   mnt_freq;
    int   mnt_passno;
};

static inline FILE *setmntent(const char *filename, const char *type) {
    return fopen(filename, type);
}

static inline struct mntent *getmntent_r(FILE *stream, struct mntent *mntbuf, char *buf, int buflen) {
    (void)stream;
    (void)mntbuf;
    (void)buf;
    (void)buflen;
    return NULL;
}

static inline int endmntent(FILE *stream) {
    if (stream) {
        fclose(stream);
    }
    return 1;
}

#endif /* _VESPERA_COMPAT_MNTENT_H */

/*
 * Minimal <gnu/libc-version.h> compatibility shim for VesperaJDK.
 */
#ifndef VESPERA_COMPAT_GNU_LIBC_VERSION_H
#define VESPERA_COMPAT_GNU_LIBC_VERSION_H

#ifdef __cplusplus
extern "C" {
#endif

static inline const char* gnu_get_libc_version(void) {
    return "vesplib";
}

static inline const char* gnu_get_libc_release(void) {
    return "stable";
}

#ifdef __cplusplus
}
#endif

#endif /* VESPERA_COMPAT_GNU_LIBC_VERSION_H */

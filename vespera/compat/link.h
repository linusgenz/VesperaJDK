/*
 * Minimal <link.h> compatibility shim for VesperaJDK.
 *
 * HotSpot uses dl_iterate_phdr() only for crash-log shared-library lookup.
 * With -DSTATIC_BUILD on VesperaOS there are no dynamically loaded JDK .so
 * modules, so returning 0 cleanly falls back to dladdr() / raw addresses.
 */
#ifndef VESPERA_COMPAT_LINK_H
#define VESPERA_COMPAT_LINK_H

#include <elf.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef ElfW
#define ElfW(type) Elf64_##type
#endif

struct dl_phdr_info {
    Elf64_Addr        dlpi_addr;
    const char*       dlpi_name;
    const Elf64_Phdr* dlpi_phdr;
    Elf64_Half        dlpi_phnum;
};

static inline int dl_iterate_phdr(int (*callback)(struct dl_phdr_info* info,
                                                  size_t size,
                                                  void* data),
                                  void* data) {
    (void)callback;
    (void)data;
    return 0;
}

#ifdef __cplusplus
}
#endif

#endif /* VESPERA_COMPAT_LINK_H */

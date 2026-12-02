/*
 * Minimal <cxxabi.h> compatibility shim for VesperaJDK.
 *
 * VesperaOS builds without libstdc++/libc++abi, so C++ symbol demangling for
 * HotSpot crash logs is not available. Returning NULL with status = -2 causes
 * ElfDecoder::demangle() to fall back to raw symbol names.
 */
#ifndef VESPERA_COMPAT_CXXABI_H
#define VESPERA_COMPAT_CXXABI_H

#include <stddef.h>

#ifdef __cplusplus
namespace __cxxabiv1 {

inline char* __cxa_demangle(const char* mangled_name,
                            char* output_buffer,
                            size_t* length,
                            int* status) {
    (void)mangled_name;
    (void)output_buffer;
    (void)length;
    if (status) {
        *status = -2;
    }
    return 0;
}

} // namespace __cxxabiv1

namespace abi = __cxxabiv1;
#endif /* __cplusplus */

#endif /* VESPERA_COMPAT_CXXABI_H */

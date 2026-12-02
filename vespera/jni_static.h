#ifndef VESPERA_JNI_STATIC_H
#define VESPERA_JNI_STATIC_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const char *name;
    void       *addr;
} vespera_jni_sym_t;

extern const vespera_jni_sym_t g_vespera_jni_symbols[];
extern const size_t            g_vespera_jni_symbol_count;

void *vespera_static_process_handle(void);
int   vespera_is_static_library_path(const char *filename);
void *vespera_static_dlsym(const char *name);

#ifdef __cplusplus
}
#endif

#endif /* VESPERA_JNI_STATIC_H */

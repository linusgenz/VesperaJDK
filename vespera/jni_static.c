/*
 * VesperaJDK Static-JNI lookup (JEP 178)
 *
 * Resolves statically linked JDK native library symbols (libjava, libzip,
 * libverify, and later libnio/libnet/libawt/liblwjgl64) without requiring
 * dlopen(NULL) support in ld-vespera.so.
 */

#include "jni_static.h"
#include "jni.h"

#include <stdlib.h>
#include <string.h>

static int g_vespera_static_handle_token = 0x564A4E49; /* "VJNI" */

void *vespera_static_process_handle(void) {
    return (void *)&g_vespera_static_handle_token;
}

static int sym_cmp(const void *key, const void *elem) {
    const char *name = (const char *)key;
    const vespera_jni_sym_t *entry = (const vespera_jni_sym_t *)elem;
    return strcmp(name, entry->name);
}

void *vespera_static_dlsym(const char *name) {
    if (!name || g_vespera_jni_symbol_count == 0) {
        return NULL;
    }
    const vespera_jni_sym_t *found = (const vespera_jni_sym_t *)bsearch(
        name,
        g_vespera_jni_symbols,
        g_vespera_jni_symbol_count,
        sizeof(vespera_jni_sym_t),
        sym_cmp
    );
    return found ? found->addr : NULL;
}

/*
 * Check whether `filename` (e.g. "/usr/lib/.../libzip.so" or "libjava.so")
 * refers to one of our statically linked JNI libraries by checking for a
 * matching `JNI_OnLoad_<libname>` symbol in the static symbol table.
 */
int vespera_is_static_library_path(const char *filename) {
    if (!filename || filename[0] == '\0') {
        return 0;
    }

    const char *base = strrchr(filename, '/');
    base = base ? (base + 1) : filename;

    if (strncmp(base, "lib", 3) != 0) {
        return 0;
    }
    base += 3;

    const char *dot = strstr(base, ".so");
    size_t len = dot ? (size_t)(dot - base) : strlen(base);
    if (len == 0 || len > 64) {
        return 0;
    }

    char onload[96];
    memcpy(onload, "JNI_OnLoad_", 11);
    memcpy(onload + 11, base, len);
    onload[11 + len] = '\0';

    return vespera_static_dlsym(onload) != NULL;
}

/*
 * JEP 178 builtin JNI_OnLoad_<libname> entry points for libraries that do
 * not define their own JNI_OnLoad in OpenJDK 8.
 */
JNIEXPORT jint JNICALL JNI_OnLoad_zip(JavaVM *vm, void *reserved) {
    (void)vm;
    (void)reserved;
    return JNI_VERSION_1_8;
}

JNIEXPORT jint JNICALL JNI_OnLoad_verify(JavaVM *vm, void *reserved) {
    (void)vm;
    (void)reserved;
    return JNI_VERSION_1_8;
}

JNIEXPORT jint JNICALL JNI_OnLoad_nio(JavaVM *vm, void *reserved) {
    (void)vm;
    (void)reserved;
    return JNI_VERSION_1_8;
}

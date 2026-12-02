/*
 * VesperaOS Static-JNI OpenJDK 8 Launcher (JEP 178)
 *
 * Links libjvm.a + libjava.a + libzip.a + libverify.a + libfdlibm.a directly
 * into a single PIE executable and launches HotSpot Zero via JNI_CreateJavaVM.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "jni.h"

#define DEFAULT_JRE_HOME "/usr/lib/jvm/openjdk-8/jre"

static void print_usage(const char *prog) {
    fprintf(stderr,
        "Usage: %s [options] <mainclass> [args...]\n"
        "   or: %s [options] -jar <jarfile> [args...]\n"
        "\n"
        "Options:\n"
        "  -cp <path>, -classpath <path>  Class search path of directories and jar/zip files\n"
        "  -D<name>=<value>               Set a system property\n"
        "  -X<option>, -XX:<option>       Pass VM option directly to HotSpot\n"
        "  -version                       Print OpenJDK version and exit\n"
        "  -help, --help                  Print this help message\n",
        prog, prog);
}

static char *dup_concat(const char *a, const char *b) {
    size_t la = strlen(a);
    size_t lb = strlen(b);
    char *out = (char *)malloc(la + lb + 1);
    if (!out) {
        return NULL;
    }
    memcpy(out, a, la);
    memcpy(out + la, b, lb + 1);
    return out;
}

static char *dot_to_slash(const char *cls_name) {
    size_t len = strlen(cls_name);
    char *out = (char *)malloc(len + 1);
    if (!out) {
        return NULL;
    }
    for (size_t i = 0; i <= len; i++) {
        out[i] = (cls_name[i] == '.') ? '/' : cls_name[i];
    }
    return out;
}

static char *resolve_jar_main_class(JNIEnv *env, const char *jar_path) {
    jclass jar_cls = (*env)->FindClass(env, "java/util/jar/JarFile");
    if (!jar_cls) return NULL;

    jmethodID jar_ctor = (*env)->GetMethodID(env, jar_cls, "<init>", "(Ljava/lang/String;)V");
    jmethodID get_manifest = (*env)->GetMethodID(env, jar_cls, "getManifest", "()Ljava/util/jar/Manifest;");
    jmethodID close_jar = (*env)->GetMethodID(env, jar_cls, "close", "()V");
    if (!jar_ctor || !get_manifest || !close_jar) return NULL;

    jstring jpath = (*env)->NewStringUTF(env, jar_path);
    jobject jar = (*env)->NewObject(env, jar_cls, jar_ctor, jpath);
    if ((*env)->ExceptionCheck(env) || !jar) return NULL;

    jobject manifest = (*env)->CallObjectMethod(env, jar, get_manifest);
    if ((*env)->ExceptionCheck(env) || !manifest) {
        (*env)->CallVoidMethod(env, jar, close_jar);
        return NULL;
    }

    jclass man_cls = (*env)->FindClass(env, "java/util/jar/Manifest");
    jmethodID get_main_attrs = (*env)->GetMethodID(env, man_cls, "getMainAttributes", "()Ljava/util/jar/Attributes;");
    jobject attrs = (*env)->CallObjectMethod(env, manifest, get_main_attrs);
    if ((*env)->ExceptionCheck(env) || !attrs) {
        (*env)->CallVoidMethod(env, jar, close_jar);
        return NULL;
    }

    jclass attrs_cls = (*env)->FindClass(env, "java/util/jar/Attributes");
    jmethodID get_value = (*env)->GetMethodID(env, attrs_cls, "getValue", "(Ljava/lang/String;)Ljava/lang/String;");
    jstring key = (*env)->NewStringUTF(env, "Main-Class");
    jstring main_cls_jstr = (jstring)(*env)->CallObjectMethod(env, attrs, get_value, key);

    char *result = NULL;
    if (main_cls_jstr && !(*env)->ExceptionCheck(env)) {
        const char *utf = (*env)->GetStringUTFChars(env, main_cls_jstr, NULL);
        if (utf) {
            result = strdup(utf);
            (*env)->ReleaseStringUTFChars(env, main_cls_jstr, utf);
        }
    }

    (*env)->CallVoidMethod(env, jar, close_jar);
    return result;
}

int main(int argc, char **argv) {
    const char *prog = (argc > 0 && argv[0]) ? argv[0] : "java";

    if (argc < 2) {
        print_usage(prog);
        return 1;
    }

    size_t max_opts = (size_t)argc + 8;
    JavaVMOption *vm_opts = (JavaVMOption *)calloc(max_opts, sizeof(JavaVMOption));
    char **owned_strs = (char **)calloc(max_opts, sizeof(char *));
    if (!vm_opts || !owned_strs) {
        fprintf(stderr, "java: out of memory\n");
        return 1;
    }

    size_t n_opts = 0;
    size_t n_owned = 0;
    int show_version = 0;
    int is_jar = 0;
    int has_classpath = 0;
    int has_java_home = 0;
    int has_headless = 0;
    int has_egd = 0;
    const char *main_target = NULL;
    int app_arg_start = argc;

    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];

        if (strcmp(arg, "-h") == 0 || strcmp(arg, "-help") == 0 || strcmp(arg, "--help") == 0 || strcmp(arg, "-?") == 0) {
            print_usage(prog);
            return 0;
        }
        if (strcmp(arg, "-version") == 0 || strcmp(arg, "--version") == 0) {
            show_version = 1;
            continue;
        }
        if (strcmp(arg, "-cp") == 0 || strcmp(arg, "-classpath") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: %s requires class path specification\n", arg);
                return 1;
            }
            char *opt = dup_concat("-Djava.class.path=", argv[++i]);
            owned_strs[n_owned++] = opt;
            vm_opts[n_opts++].optionString = opt;
            has_classpath = 1;
            continue;
        }
        if (strcmp(arg, "-jar") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: -jar requires jar file specification\n");
                return 1;
            }
            is_jar = 1;
            main_target = argv[++i];
            app_arg_start = i + 1;
            char *opt = dup_concat("-Djava.class.path=", main_target);
            owned_strs[n_owned++] = opt;
            vm_opts[n_opts++].optionString = opt;
            has_classpath = 1;
            break;
        }
        if (arg[0] == '-') {
            if (strncmp(arg, "-Djava.home=", 12) == 0) {
                has_java_home = 1;
            } else if (strncmp(arg, "-Djava.class.path=", 18) == 0) {
                has_classpath = 1;
            } else if (strncmp(arg, "-Djava.awt.headless=", 20) == 0) {
                has_headless = 1;
            } else if (strncmp(arg, "-Djava.security.egd=", 20) == 0) {
                has_egd = 1;
            }
            /* Skip launcher-only flags that HotSpot does not parse */
            if (strcmp(arg, "-server") == 0 || strcmp(arg, "-client") == 0 || strcmp(arg, "-zero") == 0) {
                continue;
            }
            vm_opts[n_opts++].optionString = (char *)arg;
            continue;
        }

        main_target = arg;
        app_arg_start = i + 1;
        break;
    }

    if (!show_version && !main_target) {
        print_usage(prog);
        return 1;
    }

    if (!has_java_home) {
        const char *env_home = getenv("JAVA_HOME");
        char *opt = NULL;
        if (env_home && env_home[0] != '\0') {
            opt = dup_concat("-Djava.home=", env_home);
        } else {
            opt = strdup("-Djava.home=" DEFAULT_JRE_HOME);
        }
        owned_strs[n_owned++] = opt;
        vm_opts[n_opts++].optionString = opt;
    }

    if (!has_classpath) {
        const char *env_cp = getenv("CLASSPATH");
        char *opt = dup_concat("-Djava.class.path=", (env_cp && env_cp[0]) ? env_cp : ".");
        owned_strs[n_owned++] = opt;
        vm_opts[n_opts++].optionString = opt;
    }

    if (!has_headless) {
        vm_opts[n_opts++].optionString = "-Djava.awt.headless=true";
    }

    if (!has_egd) {
        vm_opts[n_opts++].optionString = "-Djava.security.egd=file:/dev/./urandom";
    }

    JavaVMInitArgs vm_args;
    memset(&vm_args, 0, sizeof(vm_args));
    vm_args.version = JNI_VERSION_1_8;
    vm_args.nOptions = (jint)n_opts;
    vm_args.options = vm_opts;
    vm_args.ignoreUnrecognized = JNI_FALSE;

    JavaVM *jvm = NULL;
    JNIEnv *env = NULL;
    jint rc = JNI_CreateJavaVM(&jvm, (void **)&env, &vm_args);
    if (rc != JNI_OK || !jvm || !env) {
        fprintf(stderr, "Error: Could not create the Java Virtual Machine (rc=%d).\n", (int)rc);
        return 1;
    }

    int exit_code = 0;

    if (show_version) {
        jclass ver_cls = (*env)->FindClass(env, "sun/misc/Version");
        if (ver_cls) {
            jmethodID print_mid = (*env)->GetStaticMethodID(env, ver_cls, "print", "()V");
            if (print_mid) {
                (*env)->CallStaticVoidMethod(env, ver_cls, print_mid);
            }
        }
        if ((*env)->ExceptionCheck(env)) {
            (*env)->ExceptionDescribe(env);
            (*env)->ExceptionClear(env);
            exit_code = 1;
        }
        if (!main_target) {
            (*jvm)->DestroyJavaVM(jvm);
            goto cleanup;
        }
    }

    char *resolved_main = NULL;
    const char *class_name_dot = main_target;
    if (is_jar) {
        resolved_main = resolve_jar_main_class(env, main_target);
        if (!resolved_main) {
            if ((*env)->ExceptionCheck(env)) {
                (*env)->ExceptionDescribe(env);
                (*env)->ExceptionClear(env);
            }
            fprintf(stderr, "Error: no main manifest attribute, in %s\n", main_target);
            exit_code = 1;
            (*jvm)->DestroyJavaVM(jvm);
            goto cleanup;
        }
        class_name_dot = resolved_main;
    }

    char *class_name_slash = dot_to_slash(class_name_dot);
    jclass main_cls = (*env)->FindClass(env, class_name_slash);
    free(class_name_slash);
    free(resolved_main);

    if (!main_cls || (*env)->ExceptionCheck(env)) {
        fprintf(stderr, "Error: Could not find or load main class %s\n", main_target);
        if ((*env)->ExceptionCheck(env)) {
            (*env)->ExceptionDescribe(env);
            (*env)->ExceptionClear(env);
        }
        exit_code = 1;
        (*jvm)->DestroyJavaVM(jvm);
        goto cleanup;
    }

    jmethodID main_mid = (*env)->GetStaticMethodID(env, main_cls, "main", "([Ljava/lang/String;)V");
    if (!main_mid || (*env)->ExceptionCheck(env)) {
        fprintf(stderr, "Error: Main method not found in class %s\n", main_target);
        if ((*env)->ExceptionCheck(env)) {
            (*env)->ExceptionDescribe(env);
            (*env)->ExceptionClear(env);
        }
        exit_code = 1;
        (*jvm)->DestroyJavaVM(jvm);
        goto cleanup;
    }

    jint app_argc = (app_arg_start < argc) ? (jint)(argc - app_arg_start) : 0;
    jclass str_cls = (*env)->FindClass(env, "java/lang/String");
    jobjectArray app_args = (*env)->NewObjectArray(env, app_argc, str_cls, NULL);
    for (jint i = 0; i < app_argc; i++) {
        jstring s = (*env)->NewStringUTF(env, argv[app_arg_start + i]);
        (*env)->SetObjectArrayElement(env, app_args, i, s);
        (*env)->DeleteLocalRef(env, s);
    }

    (*env)->CallStaticVoidMethod(env, main_cls, main_mid, app_args);
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionDescribe(env);
        (*env)->ExceptionClear(env);
        exit_code = 1;
    }

    (*jvm)->DestroyJavaVM(jvm);

cleanup:
    for (size_t i = 0; i < n_owned; i++) {
        free(owned_strs[i]);
    }
    free(owned_strs);
    free(vm_opts);
    return exit_code;
}

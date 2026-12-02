/*
 * Minimal link-verification binary for libjvm.a on VesperaOS.
 *
 * References JNI_GetDefaultJavaVMInitArgs / JNI_CreateJavaVM so the linker
 * pulls in the HotSpot Zero VM and reports any missing libc/libvesp/libffi
 * symbols early.
 */
#include <stdio.h>
#include <jni.h>

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;

    JavaVMInitArgs vm_args;
    vm_args.version = JNI_VERSION_1_8;
    vm_args.nOptions = 0;
    vm_args.options = NULL;
    vm_args.ignoreUnrecognized = JNI_TRUE;

    if (JNI_GetDefaultJavaVMInitArgs(&vm_args) != JNI_OK) {
        fprintf(stderr, "JNI_GetDefaultJavaVMInitArgs failed\n");
        return 1;
    }

    JavaVM* jvm = NULL;
    JNIEnv* env = NULL;
    jint rc = JNI_CreateJavaVM(&jvm, (void**)&env, &vm_args);
    printf("JNI_CreateJavaVM returned %d (jvm=%p, env=%p)\n", (int)rc, (void*)jvm, (void*)env);
    if (rc == JNI_OK && jvm != NULL) {
        (*jvm)->DestroyJavaVM(jvm);
    }
    return (rc == JNI_OK) ? 0 : 1;
}

#include <jni.h>

/* V31-006: bounded synthetic micro-step only. Pure C, no C++ runtime so the
 * APK needs no libc++_shared.so. This is NOT a transformer training kernel,
 * not a real-weight update and not a model-quality claim. */
JNIEXPORT jfloatArray JNICALL
Java_com_hcsuda_shwty_LocalTools_nativeMicroStep(
        JNIEnv* env, jclass clazz, jfloatArray input, jfloat target, jfloat lr) {
    (void)clazz;
    jsize n = input == 0 ? 0 : (*env)->GetArrayLength(env, input);
    if (n <= 0 || n > 32) return 0;
    float x[32];
    (*env)->GetFloatArrayRegion(env, input, 0, n, x);
    for (jsize i = 0; i < n; ++i) {
        float grad = x[i] - target;
        x[i] -= lr * grad;
    }
    jfloatArray out = (*env)->NewFloatArray(env, n);
    if (out == 0) return 0;
    (*env)->SetFloatArrayRegion(env, out, 0, n, x);
    return out;
}

#include <jni.h>
#include <android/log.h>
#include <dlfcn.h>
#include <cstdint>
#include <cstring>

// Подключаем заголовок хуков (в LeviMod / PreLoader обычно используется shadowhook или dobby)
// Если используете LeviLamina, замените на #include "ll/api/memory/Hook.h"
#include "shadowhook.h"

#define LOG_TAG "ScreenStretch"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

// Коэффициент растяжения 3D-мира:
// 1.0f = обычный экран
// 0.75f = классический PvP растяг (эффект 4:3 на 16:9)
// 0.65f = сильный растяг
static float g_stretchFactor = 0.75f;

// Оригинальная функция расчёта матрицы проекции 3D-камеры
// В Bedrock 3D-рендер вызывает Camera::setFieldOfView / calculateProjectionMatrix
// Сигнатура: void (*)(void* camera, float fov, float aspect, float nearClip, float farClip)
using SetPerspectiveFn = void (*)(void* camera, float fov, float aspect, float nearClip, float farClip);
static SetPerspectiveFn orig_SetPerspective = nullptr;

void hook_SetPerspective(void* camera, float fov, float aspect, float nearClip, float farClip) {
    // Умножаем aspect ratio на наш коэффициент.
    // Это сжимает горизонтальный угол обзора камеры, из-за чего 3D-картинка растягивается по ширине экрана,
    // а 2D HUD (хотбар, прицел, инвентарь) рендерится отдельной ортографической матрицей и не искажается!
    float stretchedAspect = aspect * g_stretchFactor;

    if (orig_SetPerspective) {
        orig_SetPerspective(camera, fov, stretchedAspect, nearClip, farClip);
    }
}

// Вспомогательная функция поиска сигнатуры (AOB / Pattern Scan) в libminecraftpe.so
uintptr_t findPattern(uintptr_t start, size_t length, const uint8_t* pattern, const char* mask) {
    size_t maskLen = strlen(mask);
    for (size_t i = 0; i <= length - maskLen; i++) {
        bool found = true;
        for (size_t j = 0; j < maskLen; j++) {
            if (mask[j] == 'x' && *reinterpret_cast<uint8_t*>(start + i + j) != pattern[j]) {
                found = false;
                break;
            }
        }
        if (found) return start + i;
    }
    return 0;
}

// Точка входа, которую вызывает загрузчик LeviLauncher при старте игры
extern "C" [[gnu::visibility("default")]] void mod_init() {
    LOGI("ScreenStretch mod initializing for MC 26.52...");

    // Инициализация ShadowHook (если используется в сборке)
    shadowhook_init(SHADOWHOOK_MODE_UNIQUE, true);

    // Вариант А: Хук по экспортируемому символу (если символы не вырезаны в этой сборке)
    void* handle = dlopen("libminecraftpe.so", RTLD_NOLOAD);
    if (!handle) {
        LOGI("Failed to get handle for libminecraftpe.so");
        return;
    }

    // Ищем символ расчёта перспективы камеры
    void* targetAddr = dlsym(handle, "_ZN6Camera14setFieldOfViewEffff");
    if (!targetAddr) {
        targetAddr = dlsym(handle, "_ZN6Camera25calculateProjectionMatrixEffff");
    }

    if (targetAddr) {
        shadowhook_hook_func_addr(
            targetAddr,
            reinterpret_cast<void*>(hook_SetPerspective),
            reinterpret_cast<void**>(&orig_SetPerspective)
        );
        LOGI("Successfully hooked Camera projection!");
    } else {
        LOGI("Symbol stripped in 26.52! Use IDA/Ghidra AOB pattern or offset for libminecraftpe.so.");
    }
}

// Стандартная точка входа Android-библиотеки (срабатывает при загрузке .so)
JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* reserved) {
    mod_init();
    return JNI_VERSION_1_6;
}

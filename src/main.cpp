#include <EGL/egl.h>
#include <android/native_window.h>
#include <pl/Mod.hpp>
#include <nlohmann/json.hpp>
#include <fstream>
#include <dlfcn.h>

namespace {
    bool g_enabled = true;
    float g_stretchFactor = 1.35f;

    EGLBoolean (*orig_eglQuerySurface)(EGLDisplay dpy, EGLSurface surface, EGLint attribute, EGLint* value) = nullptr;
    int32_t (*orig_ANativeWindow_getWidth)(ANativeWindow* window) = nullptr;

    EGLBoolean hook_eglQuerySurface(EGLDisplay dpy, EGLSurface surface, EGLint attribute, EGLint* value) {
        EGLBoolean res = orig_eglQuerySurface(dpy, surface, attribute, value);
        if (g_enabled && g_stretchFactor > 1.0f && res == EGL_TRUE && attribute == EGL_WIDTH && value && *value > 500) {
            *value = static_cast<EGLint>(*value / g_stretchFactor);
        }
        return res;
    }

    int32_t hook_ANativeWindow_getWidth(ANativeWindow* window) {
        int32_t w = orig_ANativeWindow_getWidth(window);
        if (g_enabled && g_stretchFactor > 1.0f && w > 500) {
            return static_cast<int32_t>(w / g_stretchFactor);
        }
        return w;
    }
}

namespace stretch_mod {

class StretchMod {
public:
    static StretchMod& getInstance() {
        static StretchMod instance;
        return instance;
    }

    bool load() {
        auto& self = *ll::mod::NativeMod::current();
        std::ifstream f(self.getConfigDir() / "config.json");
        if (f.is_open()) {
            auto j = nlohmann::json::parse(f, nullptr, false);
            if (!j.is_discarded()) {
                if (j.contains("enabled") && j["enabled"].is_boolean()) {
                    g_enabled = j["enabled"].get<bool>();
                }
                if (j.contains("stretchFactor") && j["stretchFactor"].is_number()) {
                    g_stretchFactor = j["stretchFactor"].get<float>();
                }
            }
        }
        return true;
    }

    bool enable() {
        if (!g_enabled) return true;

        auto glossHook = reinterpret_cast<void (*)(void*, void*, void**)>(
            dlsym(RTLD_DEFAULT, "GlossHook")
        );
        if (!glossHook) return false;

        void* androidHandle = dlopen("libandroid.so", RTLD_NOW);
        if (androidHandle) {
            void* getWidthAddr = dlsym(androidHandle, "ANativeWindow_getWidth");
            if (getWidthAddr) {
                glossHook(
                    getWidthAddr,
                    reinterpret_cast<void*>(hook_ANativeWindow_getWidth),
                    reinterpret_cast<void**>(&orig_ANativeWindow_getWidth)
                );
            }
        }

        void* eglHandle = dlopen("libEGL.so", RTLD_NOW);
        if (eglHandle) {
            void* querySurfaceAddr = dlsym(eglHandle, "eglQuerySurface");
            if (querySurfaceAddr) {
                glossHook(
                    querySurfaceAddr,
                    reinterpret_cast<void*>(hook_eglQuerySurface),
                    reinterpret_cast<void**>(&orig_eglQuerySurface)
                );
            }
        }

        return orig_ANativeWindow_getWidth != nullptr || orig_eglQuerySurface != nullptr;
    }

    bool disable() {
        return true;
    }
};

} // namespace stretch_mod

PL_REGISTER_MOD(stretch_mod::StretchMod, stretch_mod::StretchMod::getInstance())

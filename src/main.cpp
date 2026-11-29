#include <GLES3/gl3.h>
#include <pl/Mod.hpp>
#include <dlfcn.h>

// Сила растяга: 1.30f (аналог 4:3)
constexpr float STRETCH_FACTOR = 1.30f;

using GlossHookFn = void (*)(void* sym_addr, void* new_func, void** old_func);
void (*orig_glViewport)(GLint x, GLint y, GLsizei width, GLsizei height) = nullptr;

void hook_glViewport(GLint x, GLint y, GLsizei width, GLsizei height) {
    if (width > 500 && height > 300 && orig_glViewport) {
        GLsizei stretchedWidth = static_cast<GLsizei>(width / STRETCH_FACTOR);
        GLint offsetX = (width - stretchedWidth) / 2;
        orig_glViewport(x + offsetX, y, stretchedWidth, height);
        return;
    }
    if (orig_glViewport) {
        orig_glViewport(x, y, width, height);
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
        return true;
    }

    bool enable() {
        void* glesHandle = dlopen("libGLESv2.so", RTLD_NOW);
        if (!glesHandle) return false;

        void* glViewportAddr = dlsym(glesHandle, "glViewport");
        if (!glViewportAddr) return false;

        // Находим функцию GlossHook напрямую из уже загруженного preloader-android
        auto glossHook = reinterpret_cast<GlossHookFn>(dlsym(RTLD_DEFAULT, "GlossHook"));
        if (!glossHook) return false;

        glossHook(
            glViewportAddr,
            reinterpret_cast<void*>(hook_glViewport),
            reinterpret_cast<void**>(&orig_glViewport)
        );
        return orig_glViewport != nullptr;
    }

    bool disable() {
        return true;
    }
};

} // namespace stretch_mod

PL_REGISTER_MOD(stretch_mod::StretchMod, stretch_mod::StretchMod::getInstance())

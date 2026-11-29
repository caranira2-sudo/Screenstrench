#include <GLES3/gl3.h>
#include <pl/Mod.hpp>
#include <dlfcn.h>

#if __has_include(<Gloss.h>)
#include <Gloss.h>
#elif __has_include(<pl/Gloss.h>)
#include <pl/Gloss.h>
#elif __has_include(<pl/Hook.h>)
#include <pl/Hook.h>
#endif

// Сила растяга: 1.30f (аналог 4:3)
constexpr float STRETCH_FACTOR = 1.30f;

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

        GlossHook(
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

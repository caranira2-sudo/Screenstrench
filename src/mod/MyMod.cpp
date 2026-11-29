#include "mod/MyMod.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <dlfcn.h>
#include <filesystem>
#include <thread>

#include <GLES3/gl3.h>
#include <pl/Hook.h>
#include <pl/Mod.hpp>

namespace clange_me {

namespace {

std::atomic<float> gStretchFactor{1.35f};
std::atomic<bool>  gEnabled{true};
std::atomic<bool>  gRunning{false};

using GlUniformMatrix4fvFn = void (*)(GLint, GLsizei, GLboolean, const GLfloat*);
GlUniformMatrix4fvFn orig_glUniformMatrix4fv = nullptr;

// Точная проверка: это именно главная 3D-камера мира, а не UI или иконка в слоте
bool isWorldPerspectiveMatrix(const GLfloat* m) {
    // 1. Базовая проверка на перспективу (m[15] == 0, |m[11]| == 1)
    if (std::abs(m[15]) > 0.001f || std::abs(std::abs(m[11]) - 1.0f) > 0.001f) {
        return false;
    }

    // 2. В матрице проекции мира не должно быть сдвигов по X и Y (m[8] == 0, m[9] == 0).
    // Элементы интерфейса и подэкранные рендеры часто используют off-center проекцию.
    if (std::abs(m[8]) > 0.001f || std::abs(m[9]) > 0.001f) {
        return false;
    }

    // 3. Проверка соотношения сторон (aspect = m[5] / m[0]).
    // У 3D-предметов в хотбаре и куклы игрока соотношение сторон квадратное (~1.0).
    // У камеры мира на телефоне соотношение сторон экрана обычно > 1.3 (или < 0.8 в портрете).
    if (std::abs(m[0]) < 0.0001f) return false;
    float aspect = std::abs(m[5] / m[0]);
    if (aspect > 0.90f && aspect < 1.15f) {
        return false; // Это 3D-иконка в инвентаре/хотбаре, не трогаем
    }

    // 4. Проверка плоскости отсечения (near plane).
    // У камеры мира near обычно ~0.05f (m[14] около -0.1f), у UI элементов другие значения.
    if (std::abs(m[14]) > 1.0f) {
        return false;
    }

    return true;
}

void hooked_glUniformMatrix4fv(GLint location, GLsizei count, GLboolean transpose, const GLfloat* value) {
    if (!orig_glUniformMatrix4fv) return;

    float stretch = gStretchFactor.load(std::memory_order_relaxed);
    if (gEnabled.load(std::memory_order_relaxed) && value != nullptr && count > 0 && count <= 16 && std::abs(stretch - 1.0f) > 0.001f) {
        if (transpose == GL_FALSE) {
            // Проверяем, есть ли среди передаваемых матриц проекция мира
            bool hasWorldMatrix = false;
            for (GLsizei i = 0; i < count; ++i) {
                if (isWorldPerspectiveMatrix(&value[i * 16])) {
                    hasWorldMatrix = true;
                    break;
                }
            }

            if (hasWorldMatrix) {
                // Используем стек вместо std::vector, чтобы не нагружать память на каждом кадре
                GLfloat modified[16 * 16];
                std::memcpy(modified, value, count * 16 * sizeof(GLfloat));

                for (GLsizei i = 0; i < count; ++i) {
                    GLfloat* mat = &modified[i * 16];
                    if (isWorldPerspectiveMatrix(mat)) {
                        mat[0] /= stretch;
                    }
                }
                orig_glUniformMatrix4fv(location, count, transpose, modified);
                return;
            }
        }
    }

    orig_glUniformMatrix4fv(location, count, transpose, value);
}

} // namespace

ClangeMeMod& ClangeMeMod::instance() {
    static ClangeMeMod instance;
    return instance;
}

ClangeMeMod::ClangeMeMod() : mSelf(*ll::mod::NativeMod::current()) {}

bool ClangeMeMod::load() {
    auto& self = getSelf();
    self.getLogger().debug("Loading...");

    std::error_code ec;
    std::filesystem::create_directories(self.getDataDir(), ec);
    if (ec) {
        self.getLogger().error("Failed to create data directory {}: {}", self.getDataDir().string(), ec.message());
        return false;
    }

    std::filesystem::create_directories(self.getConfigDir(), ec);
    if (ec) {
        self.getLogger().error("Failed to create config directory {}: {}", self.getConfigDir().string(), ec.message());
        return false;
    }

    mConfigFile.emplace();
    if (!mConfigFile->load()) {
        self.getLogger().warn("Failed to load typed config");
        return false;
    }
    mConfig = mConfigFile->value();

    gEnabled.store(mConfig.enabled);
    gStretchFactor.store(static_cast<float>(mConfig.stretchFactor));

    self.getLogger().info("Loaded {} with stretchFactor = {}", self.getName(), mConfig.stretchFactor);
    return true;
}

bool ClangeMeMod::enable() {
    auto& self = getSelf();
    self.getLogger().debug("Enabling...");

    void* glesHandle = dlopen("libGLESv3.so", RTLD_NOW | RTLD_NOLOAD);
    if (!glesHandle) {
        glesHandle = dlopen("libGLESv2.so", RTLD_NOW | RTLD_NOLOAD);
    }

    if (glesHandle) {
        void* sym = dlsym(glesHandle, "glUniformMatrix4fv");
        if (sym && !orig_glUniformMatrix4fv) {
            pl::hook::install(
                sym,
                reinterpret_cast<void*>(&hooked_glUniformMatrix4fv),
                reinterpret_cast<void**>(&orig_glUniformMatrix4fv)
            );
            self.getLogger().info("OpenGL stretch hook installed!");
        }
    }

    gRunning.store(true);
    std::thread([this]() {
        while (gRunning.load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            if (mConfigFile && mConfigFile->load()) {
                const auto& cfg = mConfigFile->value();
                gEnabled.store(cfg.enabled);
                gStretchFactor.store(static_cast<float>(cfg.stretchFactor));
            }
        }
    }).detach();

    return true;
}

bool ClangeMeMod::disable() {
    getSelf().getLogger().debug("Disabling...");
    gRunning.store(false);
    gEnabled.store(false);
    return true;
}

bool ClangeMeMod::unload() {
    getSelf().getLogger().debug("Unloading...");
    gRunning.store(false);
    mConfigFile.reset();
    return true;
}

} // namespace clange_me

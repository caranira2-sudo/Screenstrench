#include "mod/MyMod.h"

#include <atomic>
#include <chrono>
#include <cstring>
#include <dlfcn.h>
#include <filesystem>
#include <thread>
#include <vector>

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

// Проверяем, является ли матрица 4x4 матрицей 3D-перспективы (не 2D-интерфейсом)
bool isPerspectiveMatrix(const GLfloat* m) {
    // В 3D-перспективе OpenGL элемент m[11] равен -1.0f (или 1.0f), а m[15] равен 0.0f.
    // У 2D-интерфейса (кнопок, меню, HUD) m[15] всегда равен 1.0f, а m[11] равен 0.0f.
    return (std::abs(m[15]) < 0.001f) && (std::abs(std::abs(m[11]) - 1.0f) < 0.001f);
}

void hooked_glUniformMatrix4fv(GLint location, GLsizei count, GLboolean transpose, const GLfloat* value) {
    if (!orig_glUniformMatrix4fv) return;

    float stretch = gStretchFactor.load(std::memory_order_relaxed);
    if (gEnabled.load(std::memory_order_relaxed) && value != nullptr && count > 0 && std::abs(stretch - 1.0f) > 0.001f) {
        // Проверяем первую матрицу: если это 3D-камера, растягиваем её по горизонтали
        if (transpose == GL_FALSE && isPerspectiveMatrix(value)) {
            std::vector<GLfloat> modified(value, value + (count * 16));
            for (GLsizei i = 0; i < count; ++i) {
                GLfloat* mat = &modified[i * 16];
                if (isPerspectiveMatrix(mat)) {
                    mat[0] /= stretch; // Делим масштаб по X на коэффициент растяга -> картинка расширяется
                }
            }
            orig_glUniformMatrix4fv(location, count, transpose, modified.data());
            return;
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

    // Находим функцию glUniformMatrix4fv в системной библиотеке OpenGL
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

    // Фоновый поток: проверяет изменения конфига раз в 500 мс,
    // чтобы ползунок в меню LeviLauncher применялся мгновенно без перезапуска игры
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

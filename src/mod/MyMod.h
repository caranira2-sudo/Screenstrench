#include "mod/MyMod.h"
#include <atomic>
#include <system_error>
#include <pl/Mod.hpp>

// ВАЖНО: Эти инклюды могут отличаться в зависимости от версии твоего SDK.
// Если проект не соберется, возможно, нужно будет поправить пути к хедерам.
// #include <pl/api/event/EventBus.hpp>
// #include <pl/api/event/client/RenderEvent.hpp>

namespace screenstrench {

// Глобальные переменные для доступа из хуков
std::atomic<bool> gEnabled{true};
std::atomic<float> gStretchFactor{1.35f};

ScreenStrenchMod& ScreenStrenchMod::instance() {
    static ScreenStrenchMod instance;
    return instance;
}

ScreenStrenchMod::ScreenStrenchMod()
    : mSelf(*ll::mod::NativeMod::current()) {
}

bool ScreenStrenchMod::load() {
    auto& self = getSelf();
    self.getLogger().info("Loading ScreenStrench 2.0");

    std::error_code ec;
    std::filesystem::create_directories(self.getConfigDir(), ec);
    if (ec) {
        self.getLogger().error("Cannot create config directory: {}", ec.message());
        return false;
    }

    mConfigFile.emplace();
    if (!mConfigFile->load()) {
        self.getLogger().warn("Could not load configuration");
        return false;
    }
    
    mConfig = mConfigFile->value();

    if (mConfig.stretchFactor < 1.0f || mConfig.stretchFactor > 3.0f) {
        mConfig.stretchFactor = 1.35f;
    }

    gEnabled.store(mConfig.enabled);
    gStretchFactor.store(static_cast<float>(mConfig.stretchFactor));

    self.getLogger().info("ScreenStrench loaded. Factor: {}", mConfig.stretchFactor);
    return true;
}

bool ScreenStrenchMod::enable() {
    getSelf().getLogger().info("ScreenStrench enabled");

    // ЗДЕСЬ МЫ ВЕШАЕМ ХУКИ
    // В зависимости от версии API, код будет разным. 
    // Если у тебя PreLoader, скорее всего используется что-то вроде этого:
    
    /*
    pl::hook::hookFunc(
        "LevelRenderer::renderLevel", // Имя функции для хука
        [](auto* _this, auto& screenContext, auto& ...args) {
            if (!gEnabled.load()) {
                return; // Если выключено, рендерим как обычно
            }

            // 1. СОХРАНЯЕМ ОРИГИНАЛЬНУЮ МАТРИЦУ
            // В движке Bedrock матрица проекции обычно лежит в screenContext.
            // Точное имя поля нужно смотреть в SDK (например, mProjectionMatrix или getProjectionMatrix()).
            
            // 2. МЕНЯЕМ МАТРИЦУ (Растяг)
            // Если матрица - это массив float[16], то меняем элемент, отвечающий за X.
            // ПРИМЕР (не факт, что сработает без правок под твой SDK):
            // screenContext.mProjectionMatrix.m[0][0] *= gStretchFactor.load();

            // 3. ВЫЗЫВАЕМ ОРИГИНАЛЬНЫЙ РЕНДЕР
            // originalRenderLevel(_this, screenContext, args...);

            // 4. ВОЗВРАЩАЕМ МАТРИЦУ НАЗАД (чтобы UI не растянулся)
            // screenContext.mProjectionMatrix = originalMatrix;
        }
    );
    */

    return true;
}

bool ScreenStrenchMod::disable() {
    gEnabled.store(false);
    getSelf().getLogger().info("ScreenStrench disabled");
    return true;
}

bool ScreenStrenchMod::unload() {
    gEnabled.store(false);
    mConfigFile.reset();
    return true;
}

} // namespace screenstrench
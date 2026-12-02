#include "mod/MyMod.h"
#include <atomic>
#include <system_error>

// Подключи реальные заголовки событий из LeviLamina client API
// #include <ll/api/event/EventBus.h>
// #include <ll/api/event/client/RenderEvent.h>   // проверь точное имя в своей версии
// #include <ll/api/event/client/UIRenderEvent.h>

namespace screenstrench {

std::atomic<bool> gEnabled{true};
std::atomic<float> gStretchFactor{1.35f};

ScreenStrenchMod& ScreenStrenchMod::instance() {
    static ScreenStrenchMod instance;
    return instance;
}

ScreenStrenchMod::ScreenStrenchMod()
    : mSelf(*ll::mod::NativeMod::current()) {}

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

    if (mConfig.stretchFactor < 1.0 || mConfig.stretchFactor > 3.0) {
        mConfig.stretchFactor = 1.35;
    }

    gEnabled.store(mConfig.enabled);
    gStretchFactor.store(static_cast<float>(mConfig.stretchFactor));

    self.getLogger().info("ScreenStrench loaded. Factor: {}", mConfig.stretchFactor);
    return true;
}

bool ScreenStrenchMod::enable() {
    getSelf().getLogger().info("ScreenStrench enabled");

    // ЗДЕСЬ должна быть подписка на событие 3D-рендера.
    // Точный код зависит от твоей версии LeviLamina.
    // Примерная логика (псевдокод):
    //
    // ll::event::EventBus::getInstance().emplaceListener<ll::event::RenderEvent>(
    //     [](ll::event::RenderEvent& event) {
    //         if (!gEnabled.load()) return;
    //         auto& ctx = event.getScreenContext(); // проверить метод
    //         // изменить матрицу проекции ctx...
    //     }
    // );
    //
    // НЕ подписывайся на UIRenderEvent для изменения матрицы,
    // иначе растянется HUD.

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

#include "mod/MyMod.h"

#include <atomic>
#include <system_error>

namespace screenstrench {

namespace {

std::atomic<bool> gEnabled{true};
std::atomic<float> gStretchFactor{1.35f};

}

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

    std::filesystem::create_directories(
        self.getConfigDir(), ec
    );

    if (ec) {
        self.getLogger().error(
            "Cannot create config directory: {}",
            ec.message()
        );
        return false;
    }

    mConfigFile.emplace();

    if (!mConfigFile->load()) {
        self.getLogger().warn(
            "Could not load configuration"
        );
        return false;
    }

    mConfig = mConfigFile->value();

    if (mConfig.stretchFactor < 1.0 ||
        mConfig.stretchFactor > 3.0) {
        mConfig.stretchFactor = 1.35;
    }

    gEnabled.store(mConfig.enabled);
    gStretchFactor.store(
        static_cast<float>(mConfig.stretchFactor)
    );

    self.getLogger().info(
        "ScreenStrench loaded. Factor: {}",
        mConfig.stretchFactor
    );

    return true;
}

bool ScreenStrenchMod::enable() {
    getSelf().getLogger().info(
        "ScreenStrench enabled"
    );

    // Пока не изменяем EGL, Android Window,
    // игровые матрицы или координаты касаний.
    return true;
}

bool ScreenStrenchMod::disable() {
    gEnabled.store(false);

    getSelf().getLogger().info(
        "ScreenStrench disabled"
    );

    return true;
}

bool ScreenStrenchMod::unload() {
    gEnabled.store(false);
    mConfigFile.reset();

    return true;
}

} // namespace screenstrench

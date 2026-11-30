
#include <pl/Mod.hpp>

#include <atomic>

namespace screenstrench {

static std::atomic<bool> gEnabled{true};
static std::atomic<float> gStretchFactor{1.35f};

class ScreenStrenchMod {
public:
    bool load() {
        gEnabled.store(true);
        gStretchFactor.store(1.35f);
        return true;
    }

    bool enable() {
        // Безопасная основа:
        // не изменяем размеры Android Window,
        // EGL Surface и координаты Touch Input.
        return true;
    }

    bool disable() {
        gEnabled.store(false);
        return true;
    }

    bool unload() {
        gEnabled.store(false);
        return true;
    }
};

} // namespace screenstrench

PL_REGISTER_MOD(
    screenstrench::ScreenStrenchMod,
    screenstrench::ScreenStrenchMod{}
)

#include "mod/MyMod.h"
#include "mod/Phone.h"

#include <cstdlib>
#include <filesystem>
#include <mutex>

#include <pl/Input.hpp>
#include <pl/Mod.hpp>
#include <pl/ModMenu.hpp>

namespace {

constexpr const char* kModule = "pocketphone.screen";

phone::Phone gPhone;
std::mutex gMutex;
std::string gSave;
bool gActive = false;
bool gShowTouch = true;
int gPointer = -1;              // dedo que começou em cima do celular
float gTouchX = -100, gTouchY = -100;

void registerImages() {
    for (size_t i = 0; i < phone::colors.size(); ++i) {
        auto c = phone::colors[i];
        std::vector<unsigned char> px;
        for (int p = 0; p < 16; ++p) px.insert(px.end(), {c.r, c.g, c.b, 255});
        pl::modmenu::registerImage(phone::colorId(int(i)), px, 4, 4);
    }
    // Letras ampliadas 8x para ficarem nítidas.
    for (auto const& g : phone::font) {
        std::vector<unsigned char> px(40 * 56 * 4, 0);
        for (int y = 0; y < 56; ++y)
            for (int x = 0; x < 40; ++x)
                if (g.r[y / 8] & (16 >> (x / 8)))
                    for (int k = 0; k < 4; ++k) px[(y * 40 + x) * 4 + k] = 255;
        pl::modmenu::registerImage(phone::glyphId(g.c), px, 40, 56);
    }
}

// Chamar com gMutex travado.
void redraw() {
    std::vector<pl::modmenu::DrawCommand> commands;
    auto push = [&](const std::string& id, float x, float y, float w, float h) {
        commands.push_back({
            .type = pl::modmenu::DrawCommandType::Image,
            .x = x,
            .y = y,
            .w = w,
            .h = h,
            .imageId = id,
        });
    };
    if (gActive) {
        for (auto const& c : gPhone.build()) push(c.img, c.x, c.y, c.w, c.h);
        // Ponto vermelho: onde o mod acha que foi o toque.
        if (gShowTouch) push(phone::colorId(13), gTouchX - 6, gTouchY - 6, 12, 12);
    }
    pl::modmenu::submitDrawCommands(kModule, commands);
}

bool onTouch(const pl::input::TouchEvent& e) {
    std::lock_guard lock(gMutex);
    if (!gActive) return false;
    int action = e.action & 0xff;   // códigos do Android
    if (action == 0 || action == 5) {
        gTouchX = e.x;
        gTouchY = e.y;
        bool hit = gPhone.inside(e.x, e.y);
        if (hit) {
            gPointer = e.pointerId;
            if (gPhone.tap(e.x, e.y)) gPhone.save(gSave);
        }
        redraw();
        return hit;                 // não deixa o toque passar para o jogo
    }
    if (e.pointerId != gPointer) return false;
    if (action == 1 || action == 3 || action == 6) gPointer = -1;
    return true;
}

void onSetting(const std::string& key, const std::string& value) {
    std::lock_guard lock(gMutex);
    int n = std::atoi(value.c_str());
    if (key == "x") gPhone.posX = n;
    else if (key == "y") gPhone.posY = n;
    else if (key == "size" && n >= 50) gPhone.size = n;
    else if (key == "dot") gShowTouch = value == "true" || value == "1";
    else return;
    gPhone.save(gSave);
    redraw();
}

} // namespace

namespace clange_me {

ClangeMeMod& ClangeMeMod::instance() {
    static ClangeMeMod instance;
    return instance;
}

ClangeMeMod::ClangeMeMod() : mSelf(*ll::mod::NativeMod::current()) {}

bool ClangeMeMod::load() {
    std::error_code ec;
    std::filesystem::create_directories(getSelf().getDataDir(), ec);
    gSave = (getSelf().getDataDir() / "celular.txt").string();
    gPhone.load(gSave);
    return true;
}

bool ClangeMeMod::enable() {
    registerImages();
    bool ok = pl::modmenu::ModuleBuilder(kModule, "Pocket Phone")
                  .modId(getSelf().getId())
                  .description("Celular na tela. Toque no botao TEL.")
                  .defaultEnabled(true)
                  .onToggle([](std::string_view, bool enabled) {
                      std::lock_guard lock(gMutex);
                      gActive = enabled;
                      redraw();
                  })
                  .config("x", "Posicao X", pl::modmenu::ConfigType::SliderInt,
                          std::to_string(gPhone.posX), "0", "3000")
                  .config("y", "Posicao Y", pl::modmenu::ConfigType::SliderInt,
                          std::to_string(gPhone.posY), "0", "2000")
                  .config("size", "Tamanho %", pl::modmenu::ConfigType::SliderInt,
                          std::to_string(gPhone.size), "50", "500")
                  .config("dot", "Mostrar ponto do toque", pl::modmenu::ConfigType::Toggle, "true")
                  .onConfigChanged([](auto, auto key, auto value) {
                      onSetting(std::string(key), std::string(value));
                  })
                  .registerModule();
    if (!ok) {
        getSelf().getLogger().error("Falha ao registrar o modulo");
        return false;
    }

    static bool touchRegistered = false;   // o SDK não permite remover o callback
    if (!touchRegistered) {
        pl::input::registerTouchCallback(onTouch);
        touchRegistered = true;
    }

    std::lock_guard lock(gMutex);
    gActive = true;
    redraw();
    return true;
}

bool ClangeMeMod::disable() {
    {
        std::lock_guard lock(gMutex);
        gActive = false;
        redraw();
    }
    pl::modmenu::unregisterModule(kModule);
    return true;
}

bool ClangeMeMod::unload() { return true; }

} // namespace clange_me

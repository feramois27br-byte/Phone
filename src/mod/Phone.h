// Lógica e desenho do celular. Não depende do jogo nem do SDK.
#pragma once
#include <array>
#include <cstdint>
#include <ctime>
#include <fstream>
#include <string>
#include <vector>

namespace phone {

struct Cmd { std::string img; float x, y, w, h; };
struct Rgb { uint8_t r, g, b; };

inline const std::array<Rgb, 14> colors{{
    {10, 10, 12},    {255, 255, 255},                               // 0 corpo, 1 branco
    {20, 52, 96},    {0, 112, 150},   {40, 44, 52},  {24, 24, 30},   // 2-5 fundo dos temas
    {70, 130, 210},  {40, 170, 190},  {90, 100, 115}, {120, 90, 220},// 6-9 destaque dos temas
    {50, 170, 90},   {210, 70, 70},   {225, 150, 40}, {255, 60, 60}, // 10 verde 11 vermelho 12 laranja 13 toque
}};

// Fonte 5x7: cada linha usa 5 bits.
struct Glyph { char c; uint8_t r[7]; };
inline const Glyph font[] = {
 {'A',{14,17,17,31,17,17,17}},{'B',{30,17,17,30,17,17,30}},{'C',{14,17,16,16,16,17,14}},
 {'D',{30,17,17,17,17,17,30}},{'E',{31,16,16,30,16,16,31}},{'F',{31,16,16,30,16,16,16}},
 {'G',{14,17,16,23,17,17,14}},{'H',{17,17,17,31,17,17,17}},{'I',{14,4,4,4,4,4,14}},
 {'J',{7,2,2,2,2,18,12}},{'K',{17,18,20,24,20,18,17}},{'L',{16,16,16,16,16,16,31}},
 {'M',{17,27,21,21,17,17,17}},{'N',{17,25,21,19,17,17,17}},{'O',{14,17,17,17,17,17,14}},
 {'P',{30,17,17,30,16,16,16}},{'Q',{14,17,17,17,21,18,13}},{'R',{30,17,17,30,20,18,17}},
 {'S',{15,16,16,14,1,1,30}},{'T',{31,4,4,4,4,4,4}},{'U',{17,17,17,17,17,17,14}},
 {'V',{17,17,17,17,17,10,4}},{'W',{17,17,17,21,21,27,17}},{'X',{17,17,10,4,10,17,17}},
 {'Y',{17,17,10,4,4,4,4}},{'Z',{31,1,2,4,8,16,31}},
 {'0',{14,17,19,21,25,17,14}},{'1',{4,12,4,4,4,4,14}},{'2',{14,17,1,2,4,8,31}},
 {'3',{30,1,1,14,1,1,30}},{'4',{2,6,10,18,31,2,2}},{'5',{31,16,30,1,1,17,14}},
 {'6',{6,8,16,30,17,17,14}},{'7',{31,1,2,4,8,8,8}},{'8',{14,17,17,14,17,17,14}},
 {'9',{14,17,17,15,1,2,12}},{':',{0,4,4,0,4,4,0}},{'.',{0,0,0,0,0,12,12}},
 {'-',{0,0,0,31,0,0,0}},{'/',{1,1,2,4,8,16,16}},{'<',{2,4,8,16,8,4,2}},
 {'+',{0,4,4,31,4,4,0}},{'#',{10,10,31,10,31,10,10}},{'*',{0,21,14,31,14,21,0}},
};

inline std::string colorId(int c) { return "pp.c" + std::to_string(c); }
inline std::string glyphId(char c) { return "pp.g" + std::to_string(int(c)); }

enum Screen { Closed, Home, Dial, Contacts, Clock, Settings, About, Soon };

class Phone {
public:
    static constexpr float W = 180, H = 320;
    Screen screen = Closed;
    int theme = 0, wall = 0;
    int posX = 40, posY = 120, size = 250;   // px na tela, size em %
    std::string number;
    std::vector<std::string> contacts;

    float scale() const { return size / 100.f; }

    // Monta a lista de desenho e as áreas de toque (coordenadas de tela).
    std::vector<Cmd> build() {
        out.clear(); zones.clear();
        if (screen == Closed) { button(0, 0, 44, 44, 9, "TEL", "open"); return out; }
        box(0, 0, W, H, 0);
        box(5, 5, W - 10, H - 10, 2 + theme);
        if (wall == 1) for (int i = 0; i < 6; ++i) box(5, 200 + i * 18, W - 10, 9, 6 + theme);
        if (wall == 2) for (int i = 0; i < 40; ++i) box(12 + (i * 47) % 154, 24 + (i * 71) % 270, 3, 3, 1);
        text(timeText("%H:%M"), 12, 11, 1);
        text("X", 160, 11, 1); zone(146, 0, 34, 28, "close");

        switch (screen) {
        case Home: {
            static const char* name[] = {"TELEFONE", "CONTATOS", "HORA", "AJUSTES", "SOBRE",
                                         "MENSAGEM", "CAMERA", "MAPA", "MUSICA"};
            static const char* act[] = {"dial", "contacts", "clock", "settings", "about",
                                        "soon", "soon", "soon", "soon"};
            static const int col[] = {10, 12, 9, 8, 6, 8, 8, 8, 8};
            for (int i = 0; i < 9; ++i) {
                float x = 14 + (i % 3) * 54, y = 40 + (i / 3) * 62;
                box(x, y, 44, 40, col[i]);
                center(std::string(1, name[i][0]), x, y + 10, 44, 3);
                center(name[i], x - 5, y + 45, 54, 1);
                zone(x, y, 44, 52, act[i]);
            }
            break;
        }
        case Dial: {
            title("TELEFONE");
            center(number.empty() ? "DIGITE" : number, 0, 56, W, 2);
            const std::string keys = "123456789*0#";
            for (int i = 0; i < 12; ++i)
                button(20 + (i % 3) * 48, 82 + (i / 3) * 40, 42, 34, 8,
                       std::string(1, keys[i]), "k" + std::string(1, keys[i]));
            button(20, 248, 66, 30, 10, "SALVAR", "save");
            button(94, 248, 66, 30, 11, "APAGAR", "erase");
            break;
        }
        case Contacts:
            title("CONTATOS");
            if (contacts.empty()) center("VAZIO", 0, 140, W, 2);
            for (size_t i = 0; i < contacts.size(); ++i) {
                float y = 58 + i * 34.f;
                box(14, y, 152, 28, 8);
                text(contacts[i], 20, y + 11, 1);
                button(136, y + 3, 26, 22, 11, "X", "d" + std::to_string(i));
            }
            break;
        case Clock:
            title("HORA");
            center(timeText("%H:%M"), 0, 110, W, 5);
            center(timeText("%d/%m/%Y"), 0, 165, W, 2);
            button(40, 210, 100, 30, 6 + theme, "ATUALIZAR", "refresh");
            break;
        case Settings: {
            title("AJUSTES");
            static const char* t[] = {"CLASSICO", "VIDRO", "SIMPLES", "MODERNO"};
            static const char* w[] = {"LISO", "LISTRAS", "PONTOS"};
            button(20, 70, 140, 36, 6 + theme, std::string("TEMA: ") + t[theme], "theme");
            button(20, 120, 140, 36, 6 + theme, std::string("FUNDO: ") + w[wall], "wall");
            break;
        }
        case About:
            title("SOBRE");
            center("POCKET PHONE 0.1", 0, 100, W, 1);
            center("PORT NAO OFICIAL", 0, 120, W, 1);
            center("INSPIRADO NO", 0, 150, W, 1);
            center("HANDYPHONE DE MIGZU", 0, 165, W, 1);
            break;
        default:
            title("EM BREVE");
            center("AINDA NAO", 0, 130, W, 2);
            center("DISPONIVEL", 0, 155, W, 2);
        }
        button(55, 288, 70, 22, 8, "INICIO", "home");
        return out;
    }

    bool inside(float px, float py) const {
        float s = scale(), w = screen == Closed ? 44 : W, h = screen == Closed ? 44 : H;
        return px >= posX && py >= posY && px < posX + w * s && py < posY + h * s;
    }

    // Trata um toque. Retorna true se algo mudou.
    bool tap(float px, float py) {
        float x = (px - posX) / scale(), y = (py - posY) / scale();
        std::string a;
        for (auto const& z : zones)   // a última área desenhada vence
            if (x >= z.x && y >= z.y && x < z.x + z.w && y < z.y + z.h) a = z.act;
        if (a.empty()) return false;
        if (a == "open" || a == "home") screen = Home;
        else if (a == "close") screen = Closed;
        else if (a == "dial") screen = Dial;
        else if (a == "contacts") screen = Contacts;
        else if (a == "clock") screen = Clock;
        else if (a == "settings") screen = Settings;
        else if (a == "about") screen = About;
        else if (a == "soon") screen = Soon;
        else if (a == "theme") theme = (theme + 1) % 4;
        else if (a == "wall") wall = (wall + 1) % 3;
        else if (a == "erase") { if (!number.empty()) number.pop_back(); }
        else if (a == "save") {
            if (!number.empty() && contacts.size() < 6) { contacts.push_back(number); number.clear(); screen = Contacts; }
        }
        else if (a[0] == 'k') { if (number.size() < 12) number += a[1]; }
        else if (a[0] == 'd') {
            size_t i = std::stoul(a.substr(1));
            if (i < contacts.size()) contacts.erase(contacts.begin() + i);
        }
        return true;
    }

    void save(const std::string& path) const {
        std::ofstream f(path);
        f << theme << ' ' << wall << ' ' << posX << ' ' << posY << ' ' << size << '\n';
        for (auto const& c : contacts) f << c << '\n';
    }
    void load(const std::string& path) {
        std::ifstream f(path);
        int t, w, x, y, s;
        if (!(f >> t >> w >> x >> y >> s)) return;
        if (t >= 0 && t < 4) theme = t;
        if (w >= 0 && w < 3) wall = w;
        if (s >= 50 && s <= 500) size = s;
        posX = x; posY = y;
        contacts.clear();
        for (std::string c; contacts.size() < 6 && f >> c;) contacts.push_back(c);
    }

private:
    struct Zone { float x, y, w, h; std::string act; };
    std::vector<Cmd> out;
    std::vector<Zone> zones;

    static std::string timeText(const char* fmt) {
        std::time_t t = std::time(nullptr);
        std::tm tm{};
        localtime_r(&t, &tm);
        char b[32];
        std::strftime(b, sizeof b, fmt, &tm);
        return b;
    }
    void add(const std::string& id, float x, float y, float w, float h) {
        float s = scale();
        out.push_back({id, posX + x * s, posY + y * s, w * s, h * s});
    }
    void box(float x, float y, float w, float h, int c) { add(colorId(c), x, y, w, h); }
    void text(const std::string& t, float x, float y, int k) {
        for (char c : t) {
            if (c != ' ') add(glyphId(c), x, y, 5 * k, 7 * k);
            x += 6 * k;
        }
    }
    void center(const std::string& t, float x, float y, float w, int k) {
        text(t, x + (w - (t.size() * 6.f - 1) * k) / 2, y, k);
    }
    void zone(float x, float y, float w, float h, const std::string& a) { zones.push_back({x, y, w, h, a}); }
    void button(float x, float y, float w, float h, int c, const std::string& label, const std::string& a) {
        box(x, y, w, h, c);
        int k = label.size() <= 3 ? 2 : 1;
        center(label, x, y + (h - 7 * k) / 2, w, k);
        zone(x, y, w, h, a);
    }
    void title(const std::string& t) { center(t, 0, 32, W, 2); }
};

} // namespace phone

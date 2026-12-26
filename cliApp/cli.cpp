#include <iostream>
#include <string>
#include <vector>
#include <cstdint>
#include <cmath>
#include <cstdio>
#include <cerrno>
#include <csignal>
#include <chrono>
#include <thread>
#include <memory>
#include <stdexcept>

#if defined(_WIN32) || defined(_WIN64)
    #define NOMINMAX
    #include <windows.h>
#elif defined(__linux__) || defined(__unix__) || defined(__APPLE__)
    #include <unistd.h>
    #include <sys/ioctl.h>
#else
    #error "Unsupported platform"
#endif

volatile std::sig_atomic_t stopRequested = 0;

void handleInterrupt(int) {
    stopRequested = 1;
}

class xTree {
private:
    struct cell {
        uint8_t fgRed = 0, fgGreen = 0, fgBlue = 0;
        uint8_t bgRed = 0, bgGreen = 0, bgBlue = 0;
        std::string symbol;
    };

    struct led {
        std::string symbol = "O";
        int row = 0, col = 0;
        uint8_t fgRed = 255, fgGreen = 255, fgBlue = 255;
    };

    int rows = 0;
    int cols = 0;
    std::unique_ptr<cell[]> virtualDisplay;
    std::vector<led> leds;
    bool terminalReady = false;

    static constexpr int FPS = 24;
    static constexpr auto FRAME_TIME =
        std::chrono::microseconds(1000000 / FPS);

private:
    bool enableTerminalMode() {
#if defined(_WIN32) || defined(_WIN64)
        HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
        if (output == INVALID_HANDLE_VALUE || output == nullptr)
            return false;

        DWORD mode = 0;
        if (!GetConsoleMode(output, &mode))
            return false;

        if (!SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING))
            return false;

        return true;
#else
        return true;
#endif
    }

    bool updateDimensions() {
#if defined(_WIN32) || defined(_WIN64)
        HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_SCREEN_BUFFER_INFO info{};

        if (output == INVALID_HANDLE_VALUE || output == nullptr ||
            !GetConsoleScreenBufferInfo(output, &info))
            return false;

        rows = info.srWindow.Bottom - info.srWindow.Top + 1;
        cols = info.srWindow.Right - info.srWindow.Left + 1;

#elif defined(__linux__) || defined(__unix__) || defined(__APPLE__)
        winsize info{};
        if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &info) == -1)
            return false;

        rows = info.ws_row;
        cols = info.ws_col;
#else
        return false;
#endif
        return rows > 0 && cols > 0;
    }

    bool writeOutput(const std::string& out) {
        size_t sent = 0;

        while (sent < out.size()) {
#if defined(_WIN32) || defined(_WIN64)
            HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
            DWORD written = 0;
            DWORD chunk = static_cast<DWORD>(
                (out.size() - sent) > 0x7fffffff
                    ? 0x7fffffff : out.size() - sent);

            if (!WriteFile(output, out.data() + sent, chunk, &written, nullptr))
                return false;
            if (written == 0)
                return false;
            sent += written;
#else
            ssize_t written = ::write(
                STDOUT_FILENO, out.data() + sent, out.size() - sent);

            if (written < 0) {
                if (errno == EINTR) {
                    if (stopRequested) return false;
                    continue;
                }
                return false;
            }
            if (written == 0) return false;
            sent += static_cast<size_t>(written);
#endif
        }
        return true;
    }

    void cleanupTerminal() {
        // Reset attributes, show cursor, clear the display and return home.
        writeOutput("\033[0m\033[?25h\033[2J\033[H");
    }

    void makeVirtualDisplay() {
        virtualDisplay = std::make_unique<cell[]>(
            static_cast<size_t>(rows) * static_cast<size_t>(cols));
    }

    void drawBackground() {
        for (int y = 0; y < rows; ++y) {
            for (int x = 0; x < cols; ++x) {
                float u = static_cast<float>(x) / (cols > 1 ? cols - 1 : 1);
                float v = static_cast<float>(y) / (rows > 1 ? rows - 1 : 1);
                float d, glow, a;
                float red = 2, green = 2, blue = 7;

                d = v - (0.32f + 0.10f * sinf(u * 6.0f));
                glow = 1.0f / (1.0f + d * d * 180.0f);
                a = glow * 0.18f;
                red += a * 90; green += a * 15; blue += a * 100;

                d = v - (0.53f - 0.20f * u + 0.06f * sinf(u * 5.0f));
                glow = 1.0f / (1.0f + d * d * 130.0f);
                a = glow * 0.20f;
                red += a * 65; green += a * 10; blue += a * 120;

                d = v - (0.72f + 0.07f * sinf(u * 5.0f + 1.0f));
                glow = 1.0f / (1.0f + d * d * 100.0f);
                a = glow * 0.10f;
                red += a * 100; green += a * 15; blue += a * 65;

                d = v - (0.48f + 0.12f * sinf(u * 3.0f));
                glow = 1.0f / (1.0f + d * d * 20.0f);
                red += glow * 3; green += glow; blue += glow * 4;

                cell& c = virtualDisplay[y * cols + x];
                c.bgRed = static_cast<uint8_t>(red);
                c.bgGreen = static_cast<uint8_t>(green);
                c.bgBlue = static_cast<uint8_t>(blue);
            }
        }
    }

    void renderBackground() {
        std::string out;
        out.reserve(static_cast<size_t>(rows) * cols * 5);
        int r = -1, g = -1, b = -1;

        for (int y = 0; y < rows; ++y) {
            char pos[32];
            std::snprintf(pos, sizeof(pos), "\033[%d;1H", y + 1);
            out += pos;

            for (int x = 0; x < cols; ++x) {
                const cell& c = virtualDisplay[y * cols + x];
                if (r != c.bgRed || g != c.bgGreen || b != c.bgBlue) {
                    r = c.bgRed; g = c.bgGreen; b = c.bgBlue;
                    char color[48];
                    std::snprintf(color, sizeof(color),
                        "\033[48;2;%d;%d;%dm", r, g, b);
                    out += color;
                }
                out += ' ';
            }
        }
        out += "\033[0m";
        writeOutput(out);
    }

    void drawTree() {
        if (rows < 8 || cols < 8) return;

        const char* symbols = ".,:;+=*#";
        float center = (cols - 1) * 0.5f;
        int top = rows / 5;
        int height = rows - top;

        for (int t = 0; t < 7; ++t) {
            int start = top + (height * t) / 8;
            int end = (t == 6) ? rows - 1 : top + (height * (t + 2)) / 8;
            float width = cols * (0.09f + 0.035f * t);

            for (int y = start; y <= end; ++y) {
                float v = static_cast<float>(y - start) /
                          static_cast<float>(end - start);
                float half = width * v;

                for (int x = 0; x < cols; ++x) {
                    float dist = fabsf(x - center);
                    if (dist > half || half < 1.0f) continue;

                    cell& c = virtualDisplay[y * cols + x];
                    unsigned int hash = static_cast<unsigned int>(
                        x * 73856093u ^ y * 19349663u);

                    float alpha = sqrtf(1.0f - dist / half);
                    int push = static_cast<int>(alpha * 200.0f);

                    c.fgRed = static_cast<uint8_t>(
                        std::min(255, static_cast<int>(c.bgRed) + push));
                    c.fgGreen = static_cast<uint8_t>(
                        std::min(255, static_cast<int>(c.bgGreen) + push));
                    c.fgBlue = static_cast<uint8_t>(
                        std::min(255, static_cast<int>(c.bgBlue) + push));
                    c.symbol = symbols[hash % 8];
                }
            }
        }
    }

    void renderTree() {
        std::string out;
        out.reserve(static_cast<size_t>(rows) * cols * 8);
        char buf[64];

        for (int y = 0; y < rows; ++y) {
            int x = 0;
            while (x < cols) {
                cell* c = &virtualDisplay[y * cols + x];
                if (c->symbol.empty()) { ++x; continue; }

                std::snprintf(buf, sizeof(buf), "\033[%d;%dH", y + 1, x + 1);
                out += buf;

                int fr = -1, fg = -1, fb = -1;
                int br = -1, bg = -1, bb = -1;

                while (x < cols) {
                    c = &virtualDisplay[y * cols + x];
                    if (c->symbol.empty()) break;

                    if (br != c->bgRed || bg != c->bgGreen || bb != c->bgBlue) {
                        br = c->bgRed; bg = c->bgGreen; bb = c->bgBlue;
                        std::snprintf(buf, sizeof(buf),
                            "\033[48;2;%d;%d;%dm", br, bg, bb);
                        out += buf;
                    }
                    if (fr != c->fgRed || fg != c->fgGreen || fb != c->fgBlue) {
                        fr = c->fgRed; fg = c->fgGreen; fb = c->fgBlue;
                        std::snprintf(buf, sizeof(buf),
                            "\033[38;2;%d;%d;%dm", fr, fg, fb);
                        out += buf;
                    }
                    out += c->symbol;
                    ++x;
                }
            }
        }
        out += "\033[0m";
        writeOutput(out);
    }

    void drawLed(const led& l) {
        char out[160];

        for (int dy = -5; dy <= 5; ++dy) {
            for (int dx = -5; dx <= 5; ++dx) {
                float dist = sqrtf(static_cast<float>(dx * dx + dy * dy));
                if (dist > 5.0f) continue;

                int x = l.col + dx;
                int y = l.row + dy;
                if (x < 0 || x >= cols || y < 0 || y >= rows) continue;

                cell& c = virtualDisplay[y * cols + x];
                if (c.symbol.empty()) continue;

                float strength = 1.0f - dist / 5.0f;
                int r = static_cast<int>(c.fgRed * (1.0f - strength) + l.fgRed * strength);
                int g = static_cast<int>(c.fgGreen * (1.0f - strength) + l.fgGreen * strength);
                int b = static_cast<int>(c.fgBlue * (1.0f - strength) + l.fgBlue * strength);
                const std::string& symbol = (dx == 0 && dy == 0) ? l.symbol : c.symbol;

                int n = std::snprintf(out, sizeof(out),
                    "\033[%d;%dH\033[48;2;%d;%d;%dm"
                    "\033[38;2;%d;%d;%dm%s",
                    y + 1, x + 1, c.bgRed, c.bgGreen, c.bgBlue,
                    r, g, b, symbol.c_str());

                if (n > 0) writeOutput(std::string(out, static_cast<size_t>(n)));
            }
        }
    }

    void drawLeds() {
        for (const auto& l : leds) drawLed(l);
    }

    void drawStar() {
        int cx = cols / 2;
        int cy = rows / 5 - 2;
        const char* shape[5] = {
            "  *  ", " *** ", "*****", " *** ", "  *  "
        };

        std::string out;
        char buf[128];

        for (int y = 0; y < 5; ++y) {
            for (int x = 0; x < 5; ++x) {
                if (shape[y][x] == ' ') continue;
                int px = cx + x - 2;
                int py = cy + y - 2;
                if (px < 0 || px >= cols || py < 0 || py >= rows) continue;

                cell& c = virtualDisplay[py * cols + px];
                float dist = sqrtf(static_cast<float>(
                    (x - 2) * (x - 2) + (y - 2) * (y - 2)));
                float alpha = std::max(0.25f, 1.0f - dist * 0.17f);

                int r = static_cast<int>(c.bgRed * (1 - alpha) + 255 * alpha);
                int g = static_cast<int>(c.bgGreen * (1 - alpha) + 20 * alpha);
                int b = static_cast<int>(c.bgBlue * (1 - alpha) + 35 * alpha);

                int n = std::snprintf(buf, sizeof(buf),
                    "\033[%d;%dH\033[48;2;%d;%d;%dm"
                    "\033[38;2;%d;%d;%dm*",
                    py + 1, px + 1, c.bgRed, c.bgGreen, c.bgBlue, r, g, b);
                if (n > 0) out.append(buf, static_cast<size_t>(n));
            }
        }
        writeOutput(out);
    }

    void addLed(int row, int col, const std::string& hexColor) {
        if (row < 0 || row >= rows || col < 0 || col >= cols) return;
        if (hexColor.size() != 7 || hexColor[0] != '#') return;

        try {
            uint8_t r = static_cast<uint8_t>(std::stoi(hexColor.substr(1, 2), nullptr, 16));
            uint8_t g = static_cast<uint8_t>(std::stoi(hexColor.substr(3, 2), nullptr, 16));
            uint8_t b = static_cast<uint8_t>(std::stoi(hexColor.substr(5, 2), nullptr, 16));
            leds.push_back({"O", row, col, r, g, b});
        } catch (...) {
            return;
        }
    }

public:
    xTree() = default;
    xTree(const xTree&) = delete;
    xTree& operator=(const xTree&) = delete;

    void run() {
        if (!enableTerminalMode() || !updateDimensions()) {
            std::cerr << "[xTree] Unable to initialise terminal dimensions or ANSI mode.\n";
            return;
        }

        if (rows < 8 || cols < 8) {
            std::cerr << "[xTree] Terminal is too small.\n";
            return;
        }

        terminalReady = true;
        makeVirtualDisplay();

        // Hide cursor and clear once before the initial render.
        writeOutput("\033[?25l\033[2J\033[H");

        drawBackground();
        renderBackground();
        drawTree();
        renderTree();
        drawStar();

        const int LED_COUNT = 50;
        const char* colors[8] = {
            "#ffcf70", "#ff5277", "#55dfff", "#b58aff",
            "#fff0b8", "#65e69a", "#ff9848", "#789cff"
        };

        constexpr float PI2 = 6.2831853f;
        constexpr float TURNS = 5.0f;
        int top = rows / 5;
        int height = rows - top;
        float center = (cols - 1) * 0.5f;
        float phase = 0.0f;

        auto treeHalfAt = [&](int row) {
            float maxHalf = 0.0f;
            for (int t = 0; t < 7; ++t) {
                int start = top + (height * t) / 8;
                int end = (t == 6) ? rows - 1 : top + (height * (t + 2)) / 8;
                if (row < start || row > end) continue;
                float v = static_cast<float>(row - start) / (end - start);
                float half = cols * (0.09f + 0.035f * t) * v;
                if (half > maxHalf) maxHalf = half;
            }
            return maxHalf;
        };

        std::vector<int> treeRows;
        for (int y = top; y < rows; ++y) {
            for (int x = 0; x < cols; ++x) {
                if (!virtualDisplay[y * cols + x].symbol.empty()) {
                    treeRows.push_back(y);
                    break;
                }
            }
        }
        if (treeRows.empty()) return;

        auto setPosition = [&](int i, float rotation, int& r, int& c) {
            float q = (i + 0.5f) / LED_COUNT;
            int index = static_cast<int>(q * (treeRows.size() - 1) + 0.5f);
            r = treeRows[index];
            float half = treeHalfAt(r);
            float angle = q * TURNS * PI2 + rotation;
            float offset = sinf(angle) * half * 0.90f;
            c = static_cast<int>(roundf(center + offset));
            c = std::max(0, std::min(cols - 1, c));

            int middle = static_cast<int>(roundf(center));
            while (c != middle && virtualDisplay[r * cols + c].symbol.empty())
                c += (c < middle) ? 1 : -1;
        };

        leds.reserve(LED_COUNT);
        for (int i = 0; i < LED_COUNT; ++i) {
            int r, c;
            setPosition(i, 0.0f, r, c);
            addLed(r, c, colors[i % 8]);
        }

        auto nextFrame = std::chrono::steady_clock::now();

        while (!stopRequested) {
            // Restore foliage, then draw LEDs at their new positions.
            renderTree();

            for (int i = 0; i < LED_COUNT; ++i) {
                int r, c;
                setPosition(i, phase, r, c);
                leds[i].row = r;
                leds[i].col = c;
            }

            drawLeds();

            phase += 0.045f;
            if (phase >= PI2) phase -= PI2;

            nextFrame += FRAME_TIME;
            std::this_thread::sleep_until(nextFrame);
        }

        cleanupTerminal();
        terminalReady = false;
    }
};

int main() {
    std::signal(SIGINT, handleInterrupt);
    xTree tree;
    tree.run();
    return 0;
}
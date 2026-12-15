#include "display.hpp"

#include <cstdlib>
#include <iostream>
#include <string>
#if defined(_WIN32)
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

namespace ui {
namespace {
constexpr std::size_t kFrameWidth = 64;
constexpr std::size_t kContentWidth = kFrameWidth - 4;

std::size_t utf8Width(const std::string& text) {
    std::size_t width = 0;
    for (const unsigned char byte : text) {
        if ((byte & 0xC0) != 0x80)
            ++width;
    }
    return width;
}

std::string fitText(const std::string& text, std::size_t maxWidth) {
    if (utf8Width(text) <= maxWidth)
        return text;
    if (maxWidth <= 3)
        return std::string(maxWidth, '.');

    std::string result;
    std::size_t width = 0;
    for (std::size_t i = 0; i < text.size() && width < maxWidth - 3;) {
        const unsigned char lead = static_cast<unsigned char>(text[i]);
        std::size_t bytes = 1;
        if ((lead & 0xE0) == 0xC0)
            bytes = 2;
        else if ((lead & 0xF0) == 0xE0)
            bytes = 3;
        else if ((lead & 0xF8) == 0xF0)
            bytes = 4;
        if (i + bytes > text.size())
            bytes = 1;
        result.append(text, i, bytes);
        i += bytes;
        ++width;
    }
    result += "...";
    return result;
}

enum class BorderKind { Top, Divider, Bottom };

void border(BorderKind kind) {
    std::string left = "╔";
    const std::string middle = "═";
    std::string right = "╗";
    if (kind == BorderKind::Divider) {
        left = "╠";
        right = "╣";
    } else if (kind == BorderKind::Bottom) {
        left = "╚";
        right = "╝";
    }
    std::cout << left;
    for (std::size_t i = 0; i < kFrameWidth - 2; ++i)
        std::cout << middle;
    std::cout << right << '\n';
}

void interior(const std::string& text, bool selected = false) {
    const std::string prefix = selected ? "> " : "  ";
    const std::string fitted = fitText(text, kContentWidth - prefix.size());
    const auto padding = kContentWidth - prefix.size() - utf8Width(fitted);
    std::cout << "║ ";
    if (selected)
        std::cout << "\033[1;36m";
    std::cout << prefix << fitted;
    if (selected)
        std::cout << "\033[0m";
    std::cout << std::string(padding, ' ') << " ║\n";
}
}

void clear() {
#if defined(_WIN32)
    std::cout.flush();
    std::system("cls");
#else
    std::cout << "\033[2J\033[H";
#endif
    std::cout.flush();
}

Key readKey() {
#if defined(_WIN32)
    const int c = _getch();
    if (c == 0 || c == 224) {
        switch (_getch()) {
            case 72:
                return Key::Up;
            case 80:
                return Key::Down;
            case 75:
                return Key::Left;
            case 77:
                return Key::Right;
            default:
                return Key::None;
        }
    }
    if (c == 13)
        return Key::Enter;
    if (c == 'q' || c == 'Q' || c == 27)
        return Key::Quit;
    return Key::None;
#else
    termios old{};
    if (tcgetattr(STDIN_FILENO, &old) != 0) {
        std::string line;
        std::getline(std::cin, line);
        return line.empty() ? Key::Enter : (line == "q" || line == "Q" ? Key::Quit : Key::None);
    }
    termios raw = old;
    raw.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    unsigned char c = 0;
    const auto count = read(STDIN_FILENO, &c, 1);
    if (count != 1) {
        tcsetattr(STDIN_FILENO, TCSANOW, &old);
        return Key::None;
    }
    Key result = Key::None;
    if (c == 27) {
        unsigned char seq[2]{};
        if (read(STDIN_FILENO, &seq[0], 1) == 1 && read(STDIN_FILENO, &seq[1], 1) == 1 && seq[0] == '[') {
            if (seq[1] == 'A')
                result = Key::Up;
            if (seq[1] == 'B')
                result = Key::Down;
            if (seq[1] == 'C')
                result = Key::Right;
            if (seq[1] == 'D')
                result = Key::Left;
        } else
            result = Key::Quit;
    }
    if (c == '\n' || c == '\r')
        result = Key::Enter;
    if (c == 'q' || c == 'Q')
        result = Key::Quit;
    tcsetattr(STDIN_FILENO, TCSANOW, &old);
    return result;
#endif
}

void render(const std::string& title, const std::function<void()>& content) {
    clear();
    border(BorderKind::Top);
    interior("Cafe P.O.S. System");
    border(BorderKind::Divider);
    interior(title);
    border(BorderKind::Divider);
    content();
    border(BorderKind::Bottom);
    std::cout.flush();
}

void row(const std::string& text, bool selected) {
    interior(text, selected);
}

void hint(const std::string& text) {
    if (!text.empty())
        interior("");
    interior(text);
}
}

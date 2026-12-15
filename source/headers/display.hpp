#pragma once
#include <functional>
#include <string>

namespace ui {
enum class Key { None, Up, Down, Left, Right, Enter, Quit };
void clear();
Key readKey();
void render(const std::string& title, const std::function<void()>& content);
void row(const std::string& text, bool selected = false);
void hint(const std::string& text);
}

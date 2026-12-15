#include "MenuService.hpp"

#include <set>
#include <stdexcept>

namespace cafe {
MenuService::MenuService(std::vector<MenuItemPtr> items) : items_(std::move(items)) {
    std::set<int> ids;
    for (const auto& item : items_)
        if (!item || !ids.insert(item->id()).second)
            throw std::invalid_argument("Пустая позиция или повторяющийся ID меню");
}

MenuItemPtr MenuService::find(int id) const {
    for (const auto& item : items_)
        if (item->id() == id)
            return item;
    throw std::out_of_range("Позиция меню не найдена: " + std::to_string(id));
}
}

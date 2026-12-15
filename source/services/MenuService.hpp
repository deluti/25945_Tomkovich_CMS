#pragma once
#include <vector>

#include "../models/MenuItem.hpp"

namespace cafe {
class MenuService {
   public:
    explicit MenuService(std::vector<MenuItemPtr> items);

    const std::vector<MenuItemPtr>& items() const noexcept {
        return items_;
    }

    MenuItemPtr find(int id) const;

   private:
    std::vector<MenuItemPtr> items_;
};
}

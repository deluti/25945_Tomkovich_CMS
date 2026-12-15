#pragma once
#include <stdexcept>

#include "MenuItem.hpp"

namespace cafe {
class Beverage final : public MenuItem {
   public:
    Beverage(int id, std::string name, Money price, int volume)
        : MenuItem(id, std::move(name), price), volume_(volume) {
        if (volume <= 0)
            throw std::invalid_argument("Объём должен быть положительным");
    }

    int volume() const noexcept {
        return volume_;
    }

    bool isDish() const noexcept override {
        return false;
    }

    std::string type() const override {
        return "drink";
    }

   private:
    int volume_;
};
}

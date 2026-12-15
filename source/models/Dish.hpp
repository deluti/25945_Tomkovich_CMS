#pragma once
#include <stdexcept>

#include "MenuItem.hpp"

namespace cafe {
class Dish final : public MenuItem {
   public:
    Dish(int id, std::string name, Money price, int weight)
        : MenuItem(id, std::move(name), price), weight_(weight) {
        if (weight <= 0)
            throw std::invalid_argument("Вес должен быть положительным");
    }

    int weight() const noexcept {
        return weight_;
    }

    bool isDish() const noexcept override {
        return true;
    }

    std::string type() const override {
        return "dish";
    }

   private:
    int weight_;
};
}

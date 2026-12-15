#pragma once
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace cafe {
using Money = std::int64_t;

class MenuItem {
   public:
    MenuItem(int id, std::string name, Money price) : id_(id), name_(std::move(name)), price_(price) {
        if (id <= 0 || name_.empty() || price <= 0)
            throw std::invalid_argument("Некорректная позиция меню");
    }

    virtual ~MenuItem() = default;

    int id() const noexcept {
        return id_;
    }

    const std::string& name() const noexcept {
        return name_;
    }

    Money price() const noexcept {
        return price_;
    }

    virtual bool isDish() const noexcept = 0;
    virtual std::string type() const = 0;

   private:
    int id_;
    std::string name_;
    Money price_;
};

using MenuItemPtr = std::shared_ptr<const MenuItem>;
}

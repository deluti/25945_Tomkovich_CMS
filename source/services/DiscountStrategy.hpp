#pragma once
#include <algorithm>
#include <memory>
#include <stdexcept>

#include "../models/MenuItem.hpp"

namespace cafe {
class DiscountStrategy {
   public:
    virtual ~DiscountStrategy() = default;
    virtual Money calculate(Money subtotal) const = 0;
    virtual std::string kind() const = 0;
    virtual Money value() const noexcept = 0;
};

class NoDiscount final : public DiscountStrategy {
   public:
    Money calculate(Money) const override {
        return 0;
    }

    std::string kind() const override {
        return "none";
    }

    Money value() const noexcept override {
        return 0;
    }
};

class PercentDiscount final : public DiscountStrategy {
   public:
    explicit PercentDiscount(int percent) : percent_(percent) {
        if (percent < 0 || percent > 100)
            throw std::invalid_argument("Процент скидки должен быть от 0 до 100");
    }

    Money calculate(Money subtotal) const override {
        return (subtotal / 100) * percent_ + (subtotal % 100) * percent_ / 100;
    }

    std::string kind() const override {
        return "percent";
    }

    Money value() const noexcept override {
        return percent_;
    }

   private:
    int percent_;
};

class FixedDiscount final : public DiscountStrategy {
   public:
    explicit FixedDiscount(Money amount) : amount_(amount) {
        if (amount < 0)
            throw std::invalid_argument("Скидка не может быть отрицательной");
    }

    Money calculate(Money subtotal) const override {
        return std::min(amount_, subtotal);
    }

    std::string kind() const override {
        return "fixed";
    }

    Money value() const noexcept override {
        return amount_;
    }

   private:
    Money amount_;
};

inline std::unique_ptr<DiscountStrategy> makeDiscount(const std::string& kind, Money value) {
    if (kind == "none")
        return std::make_unique<NoDiscount>();
    if (kind == "percent")
        return std::make_unique<PercentDiscount>(static_cast<int>(value));
    if (kind == "fixed")
        return std::make_unique<FixedDiscount>(value);
    throw std::invalid_argument("Неизвестный тип скидки: " + kind);
}
}

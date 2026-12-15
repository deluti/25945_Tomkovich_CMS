#pragma once
#include <vector>

#include "../services/DiscountStrategy.hpp"
#include "../services/OrderState.hpp"
#include "MenuItem.hpp"

namespace cafe {
struct OrderLine {
    MenuItemPtr item;
    int quantity;
};

class Order {
   public:
    Order(int id, std::string createdAt);
    Order(const Order& other);
    Order& operator=(const Order& other);
    Order(Order&&) noexcept = default;
    Order& operator=(Order&&) noexcept = default;

    int id() const noexcept {
        return id_;
    }

    const std::string& createdAt() const noexcept {
        return createdAt_;
    }

    const std::vector<OrderLine>& lines() const noexcept {
        return lines_;
    }

    OrderState state() const noexcept {
        return state_;
    }

    Money subtotal() const;
    Money discountAmount() const;
    Money total() const;

    const DiscountStrategy& discount() const noexcept {
        return *discount_;
    }

    void addItem(MenuItemPtr item, int quantity);
    void setQuantity(std::size_t index, int quantity);
    void setDiscount(std::unique_ptr<DiscountStrategy> discount);

    void setState(OrderState state) noexcept {
        state_ = state;
    }

   private:
    int id_;
    std::string createdAt_;
    std::vector<OrderLine> lines_;
    OrderState state_ = OrderState::Pending;
    std::unique_ptr<DiscountStrategy> discount_ = std::make_unique<NoDiscount>();
};
}

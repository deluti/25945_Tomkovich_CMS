#include "Order.hpp"

#include <limits>
#include <stdexcept>

namespace cafe {
Order::Order(int id, std::string createdAt) : id_(id), createdAt_(std::move(createdAt)) {
    if (id <= 0 || createdAt_.empty())
        throw std::invalid_argument("Некорректные данные заказа");
}

Order::Order(const Order& other)
    : id_(other.id_),
      createdAt_(other.createdAt_),
      lines_(other.lines_),
      state_(other.state_),
      discount_(makeDiscount(other.discount_->kind(), other.discount_->value())) {}

Order& Order::operator=(const Order& other) {
    if (this != &other) {
        id_ = other.id_;
        createdAt_ = other.createdAt_;
        lines_ = other.lines_;
        state_ = other.state_;
        discount_ = makeDiscount(other.discount_->kind(), other.discount_->value());
    }
    return *this;
}

Money Order::subtotal() const {
    Money result = 0;
    for (const auto& line : lines_) {
        if (line.quantity > 0 &&
            line.item->price() > (std::numeric_limits<Money>::max() - result) / line.quantity)
            throw std::overflow_error("Переполнение суммы заказа");
        result += line.item->price() * line.quantity;
    }
    return result;
}

Money Order::discountAmount() const {
    return discount_->calculate(subtotal());
}

Money Order::total() const {
    return subtotal() - discountAmount();
}

void Order::addItem(MenuItemPtr item, int quantity) {
    if (!item || quantity <= 0 || quantity > 99)
        throw std::invalid_argument("Количество должно быть от 1 до 99");
    for (auto& line : lines_)
        if (line.item->id() == item->id()) {
            if (line.quantity + quantity > 99)
                throw std::invalid_argument("В заказе не может быть больше 99 единиц позиции");
            line.quantity += quantity;
            return;
        }
    lines_.push_back({std::move(item), quantity});
}

void Order::setQuantity(std::size_t index, int quantity) {
    if (index >= lines_.size() || quantity < 0 || quantity > 99)
        throw std::invalid_argument("Некорректная позиция или количество");
    if (quantity == 0)
        lines_.erase(lines_.begin() + static_cast<std::ptrdiff_t>(index));
    else
        lines_[index].quantity = quantity;
}

void Order::setDiscount(std::unique_ptr<DiscountStrategy> discount) {
    if (!discount)
        throw std::invalid_argument("Стратегия скидки не задана");
    discount_ = std::move(discount);
}
}

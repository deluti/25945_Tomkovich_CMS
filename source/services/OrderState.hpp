#pragma once
#include <stdexcept>
#include <string>

namespace cafe {
enum class OrderState { Pending, Preparing, Ready };

inline std::string toString(OrderState state) {
    switch (state) {
        case OrderState::Pending:
            return "pending";
        case OrderState::Preparing:
            return "preparing";
        case OrderState::Ready:
            return "ready";
    }
    throw std::invalid_argument("Неизвестный статус");
}

inline OrderState orderStateFromString(const std::string& state) {
    if (state == "pending")
        return OrderState::Pending;
    if (state == "preparing")
        return OrderState::Preparing;
    if (state == "ready")
        return OrderState::Ready;
    throw std::invalid_argument("Неизвестный статус заказа: " + state);
}
}

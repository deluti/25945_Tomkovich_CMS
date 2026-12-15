#pragma once
#include <vector>

#include "../models/Order.hpp"
#include "MenuService.hpp"
#include "OrderState.hpp"

namespace cafe {
class OrderService {
   public:
    explicit OrderService(MenuService menu, std::vector<Order> orders = {});
    Order createOrder();
    void addItem(Order& order, int menuId, int quantity) const;
    void setQuantity(Order& order, std::size_t index, int quantity) const;
    void setDiscount(Order& order, std::unique_ptr<DiscountStrategy> discount) const;
    void submit(Order& order);
    bool transition(Order& order, OrderState target);
    Order* findOrder(int id) noexcept;

    const std::vector<Order>& orders() const noexcept {
        return orders_;
    }

    void replaceOrders(std::vector<Order> orders);

   private:
    MenuService menu_;
    std::vector<Order> orders_;
    int nextId_ = 1;
};
}

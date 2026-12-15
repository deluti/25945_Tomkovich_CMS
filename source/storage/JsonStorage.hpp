#pragma once
#include <string>
#include <vector>

#include "../models/Order.hpp"
#include "../services/MenuService.hpp"

namespace cafe {
class JsonStorage {
   public:
    JsonStorage(std::string menuPath, std::string ordersPath);
    std::vector<MenuItemPtr> loadMenu() const;
    std::vector<Order> loadOrders() const;
    void saveOrders(const std::vector<Order>& orders) const;

   private:
    std::string menuPath_, ordersPath_;
};
}

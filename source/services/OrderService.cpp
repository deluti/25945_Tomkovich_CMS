#include "OrderService.hpp"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace cafe {
namespace {
std::string now() {
    const auto time = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm tm{};
#if defined(_WIN32)
    localtime_s(&tm, &time);
#else
    localtime_r(&time, &tm);
#endif
    std::ostringstream out;
    out << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return out.str();
}
}

OrderService::OrderService(MenuService menu, std::vector<Order> orders) : menu_(std::move(menu)) {
    replaceOrders(std::move(orders));
}

void OrderService::replaceOrders(std::vector<Order> orders) {
    std::sort(orders.begin(), orders.end(), [](const Order& a, const Order& b) { return a.id() < b.id(); });
    for (std::size_t i = 1; i < orders.size(); ++i)
        if (orders[i - 1].id() == orders[i].id())
            throw std::invalid_argument("Повторяющийся ID заказа");
    orders_ = std::move(orders);
    if (!orders_.empty() && orders_.back().id() == std::numeric_limits<int>::max())
        throw std::overflow_error("Исчерпаны ID заказов");
    nextId_ = orders_.empty() ? 1 : orders_.back().id() + 1;
}

Order OrderService::createOrder() {
    if (nextId_ == std::numeric_limits<int>::max())
        throw std::overflow_error("Исчерпаны ID заказов");
    return Order(nextId_++, now());
}

void OrderService::addItem(Order& order, int menuId, int quantity) const {
    const auto item = menu_.find(menuId);
    order.addItem(item, quantity);
}

void OrderService::setQuantity(Order& order, std::size_t index, int quantity) const {
    order.setQuantity(index, quantity);
}

void OrderService::setDiscount(Order& order, std::unique_ptr<DiscountStrategy> discount) const {
    order.setDiscount(std::move(discount));
}

void OrderService::submit(Order& order) {
    if (order.lines().empty())
        throw std::invalid_argument("Нельзя оформить пустой заказ");
    if (findOrder(order.id()))
        throw std::invalid_argument("Заказ уже сохранён");
    orders_.push_back(order);
}

bool OrderService::transition(Order& order, OrderState target) {
    const bool allowed = (order.state() == OrderState::Pending && target == OrderState::Preparing) ||
                         (order.state() == OrderState::Preparing && target == OrderState::Ready);
    if (!allowed)
        return false;
    order.setState(target);
    if (auto* stored = findOrder(order.id()))
        stored->setState(target);
    return true;
}

Order* OrderService::findOrder(int id) noexcept {
    for (auto& order : orders_)
        if (order.id() == id)
            return &order;
    return nullptr;
}
}

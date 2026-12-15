#include <gtest/gtest.h>

#include "models/Beverage.hpp"
#include "models/Order.hpp"
#include "services/OrderService.hpp"
using namespace cafe;

namespace {
MenuItemPtr coffee() {
    return std::make_shared<Beverage>(1, "Кофе", 1250, 250);
}
}

TEST(OrderTests, CreatesEmptyOrder) {
    Order order(1, "2026-01-01");
    EXPECT_TRUE(order.lines().empty());
    EXPECT_EQ(order.total(), 0);
}

TEST(OrderTests, AddsAndMergesItems) {
    Order order(1, "date");
    order.addItem(coffee(), 2);
    order.addItem(coffee(), 1);
    ASSERT_EQ(order.lines().size(), 1U);
    EXPECT_EQ(order.lines()[0].quantity, 3);
}

TEST(OrderTests, RemovesItemWithZeroQuantity) {
    Order order(1, "date");
    order.addItem(coffee(), 2);
    order.setQuantity(0, 0);
    EXPECT_TRUE(order.lines().empty());
}

TEST(OrderTests, ChangesQuantityAndCalculatesSubtotal) {
    Order order(1, "date");
    order.addItem(coffee(), 2);
    order.setQuantity(0, 3);
    EXPECT_EQ(order.subtotal(), 3750);
}

TEST(OrderTests, RejectsInvalidQuantity) {
    Order order(1, "date");
    EXPECT_THROW(order.addItem(coffee(), 0), std::invalid_argument);
}

TEST(OrderTests, EmptyOrderHasZeroTotal) {
    Order order(1, "date");
    EXPECT_EQ(order.total(), 0);
}

TEST(OrderTests, ServiceRejectsEmptyOrder) {
    MenuService menu({coffee()});
    OrderService service(menu);
    auto order = service.createOrder();
    EXPECT_THROW(service.submit(order), std::invalid_argument);
}

TEST(OrderTests, OnlyAllowsForwardStateTransitions) {
    MenuService menu({coffee()});
    OrderService service(menu);
    auto order = service.createOrder();
    service.addItem(order, 1, 1);
    service.submit(order);
    EXPECT_FALSE(service.transition(order, OrderState::Ready));
    EXPECT_TRUE(service.transition(order, OrderState::Preparing));
    EXPECT_TRUE(service.transition(order, OrderState::Ready));
    EXPECT_FALSE(service.transition(order, OrderState::Pending));
}

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>

#include "services/OrderService.hpp"
#include "storage/JsonStorage.hpp"
using namespace cafe;

namespace {
class StorageFixture : public ::testing::Test {
   protected:
    std::filesystem::path dir = std::filesystem::temp_directory_path() / "cafe_pos_storage_test";
    std::filesystem::path menuFile = dir / "menu.json", ordersFile = dir / "orders.json";

    void SetUp() override {
        std::filesystem::remove_all(dir);
        std::filesystem::create_directories(dir);
        std::ofstream(menuFile)
            << R"({"drinks":[{"id":1,"name":"Чай","price":500,"volume":250}],"dishes":[]})";
    }

    void TearDown() override {
        std::filesystem::remove_all(dir);
    }

    JsonStorage storage{menuFile.string(), ordersFile.string()};
};
}

TEST_F(StorageFixture, SavesAndLoadsOrder) {
    MenuService menu(storage.loadMenu());
    OrderService service(menu);
    auto order = service.createOrder();
    service.addItem(order, 1, 2);
    service.submit(order);
    storage.saveOrders(service.orders());
    auto loaded = storage.loadOrders();
    ASSERT_EQ(loaded.size(), 1U);
    EXPECT_EQ(loaded[0].total(), 1000);
    EXPECT_EQ(loaded[0].lines()[0].quantity, 2);
}

TEST_F(StorageFixture, RestoresHistoricalPriceAfterMenuChanges) {
    MenuService menu(storage.loadMenu());
    OrderService service(menu);
    auto order = service.createOrder();
    service.addItem(order, 1, 2);
    service.submit(order);
    storage.saveOrders(service.orders());
    std::ofstream(menuFile, std::ios::trunc)
        << R"({"drinks":[{"id":1,"name":"Другой чай","price":900,"volume":300}],"dishes":[]})";
    auto loaded = storage.loadOrders();
    ASSERT_EQ(loaded.size(), 1U);
    EXPECT_EQ(loaded[0].lines()[0].item->name(), "Чай");
    EXPECT_EQ(loaded[0].total(), 1000);
}

TEST_F(StorageFixture, RestoresOrderStatus) {
    MenuService menu(storage.loadMenu());
    OrderService service(menu);
    auto order = service.createOrder();
    service.addItem(order, 1, 1);
    service.submit(order);
    ASSERT_TRUE(service.transition(order, OrderState::Preparing));
    storage.saveOrders(service.orders());
    auto loaded = storage.loadOrders();
    ASSERT_EQ(loaded.size(), 1U);
    EXPECT_EQ(loaded[0].state(), OrderState::Preparing);
}

TEST_F(StorageFixture, RejectsCorruptedJson) {
    std::ofstream(ordersFile) << "{broken";
    EXPECT_THROW(storage.loadOrders(), std::runtime_error);
}

TEST_F(StorageFixture, RejectsDuplicateMenuIds) {
    std::ofstream(menuFile)
        << R"({"drinks":[{"id":1,"name":"Чай","price":500,"volume":250}],"dishes":[{"id":1,"name":"Пирог","price":800,"weight":100}]})";
    EXPECT_THROW(storage.loadMenu(), std::runtime_error);
}

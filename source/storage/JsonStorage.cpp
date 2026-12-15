#include "JsonStorage.hpp"

#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <set>
#include <stdexcept>

#include "../models/Beverage.hpp"
#include "../models/Dish.hpp"
#include "../services/OrderState.hpp"

namespace cafe {
using json = nlohmann::json;

JsonStorage::JsonStorage(std::string menuPath, std::string ordersPath)
    : menuPath_(std::move(menuPath)), ordersPath_(std::move(ordersPath)) {}

std::vector<MenuItemPtr> JsonStorage::loadMenu() const {
    std::ifstream in(menuPath_);
    if (!in)
        throw std::runtime_error("Не удалось открыть меню: " + menuPath_);
    json root;
    try {
        in >> root;
    } catch (const std::exception& e) {
        throw std::runtime_error("Ошибка JSON меню: " + std::string(e.what()));
    }
    if (!root.is_object() || !root.contains("drinks") || !root.contains("dishes") ||
        !root["drinks"].is_array() || !root["dishes"].is_array())
        throw std::runtime_error("Меню должно содержать массивы drinks и dishes");
    std::vector<MenuItemPtr> result;
    std::set<int> ids;
    auto read = [&](const json& array, bool dishes) {
        for (const auto& value : array) {
            if (!value.is_object() || !value.contains("id") || !value.contains("name") ||
                !value.contains("price") || !value["id"].is_number_integer() || !value["name"].is_string() ||
                !value["price"].is_number_integer())
                throw std::runtime_error("Некорректная запись меню");
            const int id = value["id"].get<int>();
            const auto price = value["price"].get<Money>();
            const std::string name = value["name"].get<std::string>();
            if (!ids.insert(id).second)
                throw std::runtime_error("Повторяющийся ID меню: " + std::to_string(id));
            if (price <= 0)
                throw std::runtime_error("Цена должна быть положительной (копейки), ID " +
                                         std::to_string(id));
            if (dishes) {
                if (!value.contains("weight") || !value["weight"].is_number_integer())
                    throw std::runtime_error("Для блюда нужен целый weight");
                result.push_back(std::make_shared<Dish>(id, name, price, value["weight"].get<int>()));
            } else {
                if (!value.contains("volume") || !value["volume"].is_number_integer())
                    throw std::runtime_error("Для напитка нужен целый volume");
                result.push_back(std::make_shared<Beverage>(id, name, price, value["volume"].get<int>()));
            }
        }
    };
    try {
        read(root["drinks"], false);
        read(root["dishes"], true);
    } catch (const std::exception& e) {
        throw std::runtime_error("Некорректное меню: " + std::string(e.what()));
    }
    if (result.empty())
        throw std::runtime_error("Меню не содержит позиций");
    return result;
}

std::vector<Order> JsonStorage::loadOrders() const {
    if (!std::filesystem::exists(ordersPath_))
        return {};
    std::ifstream in(ordersPath_);
    if (!in)
        throw std::runtime_error("Не удалось открыть заказы: " + ordersPath_);
    json root;
    try {
        in >> root;
    } catch (const std::exception& e) {
        throw std::runtime_error("Повреждён JSON заказов: " + std::string(e.what()));
    }
    if (!root.is_array())
        throw std::runtime_error("Файл заказов должен быть JSON-массивом");
    std::vector<Order> orders;
    std::set<int> ids;
    try {
        for (const auto& data : root) {
            int id = data.at("id").get<int>();
            if (!ids.insert(id).second)
                throw std::runtime_error("Повторяющийся ID заказа");
            Order order(id, data.at("created_at").get<std::string>());
            order.setState(orderStateFromString(data.at("status").get<std::string>()));
            const auto& discount = data.at("discount");
            order.setDiscount(
                makeDiscount(discount.at("type").get<std::string>(), discount.at("value").get<Money>()));
            for (const auto& line : data.at("items")) {
                const int itemId = line.at("menu_id").get<int>();
                const auto quantity = line.at("quantity").get<int>();
                const auto itemName = line.at("name").get<std::string>();
                const auto itemPrice = line.at("unit_price").get<Money>();
                const auto itemType = line.at("type").get<std::string>();
                MenuItemPtr item;
                if (itemType == "dish")
                    item = std::make_shared<Dish>(itemId, itemName, itemPrice, line.at("weight").get<int>());
                else if (itemType == "drink")
                    item =
                        std::make_shared<Beverage>(itemId, itemName, itemPrice, line.at("volume").get<int>());
                else
                    throw std::runtime_error("Неизвестный тип позиции в заказе");
                order.addItem(std::move(item), quantity);
            }
            if (order.lines().empty())
                throw std::runtime_error("В сохранённом заказе нет позиций");
            orders.push_back(std::move(order));
        }
    } catch (const std::exception& e) {
        throw std::runtime_error("Некорректные данные заказов: " + std::string(e.what()));
    }
    return orders;
}

void JsonStorage::saveOrders(const std::vector<Order>& orders) const {
    json root = json::array();
    for (const auto& order : orders) {
        json items = json::array();
        for (const auto& line : order.lines()) {
            json storedLine{{"menu_id", line.item->id()},
                            {"name", line.item->name()},
                            {"type", line.item->type()},
                            {"unit_price", line.item->price()},
                            {"quantity", line.quantity}};
            if (const auto* dish = dynamic_cast<const Dish*>(line.item.get()))
                storedLine["weight"] = dish->weight();
            if (const auto* drink = dynamic_cast<const Beverage*>(line.item.get()))
                storedLine["volume"] = drink->volume();
            items.push_back(std::move(storedLine));
        }
        root.push_back(
            {{"id", order.id()},
             {"created_at", order.createdAt()},
             {"status", toString(order.state())},
             {"discount", {{"type", order.discount().kind()}, {"value", order.discount().value()}}},
             {"items", items}});
    }
    const std::filesystem::path target(ordersPath_);
    if (!target.parent_path().empty())
        std::filesystem::create_directories(target.parent_path());
    const auto temp = target.string() + ".tmp";
    {
        std::ofstream out(temp, std::ios::trunc);
        if (!out)
            throw std::runtime_error("Не удалось записать файл заказов");
        out << root.dump(2) << '\n';
        if (!out)
            throw std::runtime_error("Ошибка при записи заказов");
    }
    std::error_code ec;
    std::filesystem::rename(temp, target, ec);
    if (ec) {
        std::filesystem::remove(target, ec);
        ec.clear();
        std::filesystem::rename(temp, target, ec);
    }
    if (ec)
        throw std::runtime_error("Не удалось заменить файл заказов: " + ec.message());
}
}

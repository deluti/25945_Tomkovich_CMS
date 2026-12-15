#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "display.hpp"
#include "models/Order.hpp"
#include "services/MenuService.hpp"
#include "services/OrderService.hpp"
#include "storage/JsonStorage.hpp"

#if defined(_WIN32)
#include <windows.h>
#endif

namespace {
using namespace cafe;

std::string statusName(OrderState state) {
    switch (state) {
        case OrderState::Pending:
            return "Ожидает";
        case OrderState::Preparing:
            return "Готовится";
        case OrderState::Ready:
            return "Готов";
    }
    return "Неизвестно";
}

std::string money(Money amount) {
    std::ostringstream out;
    out << amount / 100 << '.' << std::setw(2) << std::setfill('0') << amount % 100 << " ₽";
    return out.str();
}

void pause() {
    std::cout << "\nНажмите любую клавишу, чтобы продолжить..." << std::flush;
    (void)ui::readKey();
}

void showReceipt(const Order& order) {
    ui::clear();
    std::cout << "ЧЕК №" << order.id() << "\nДата: " << order.createdAt() << "\n\n";
    for (const auto& line : order.lines()) {
        std::cout << line.item->name() << " × " << line.quantity << "\n  " << money(line.item->price())
                  << " × " << line.quantity << " = " << money(line.item->price() * line.quantity) << '\n';
    }
    std::cout << "\nСумма:       " << money(order.subtotal()) << "\nСкидка:     -"
              << money(order.discountAmount()) << "\nК оплате:    " << money(order.total())
              << "\nСтатус:      " << statusName(order.state()) << '\n';
    pause();
}

template <typename T>
const T* choose(const std::vector<T>& values, const std::string& title) {
    if (values.empty())
        return nullptr;
    int selected = 0;
    for (;;) {
        ui::render(title, [&] {
            for (std::size_t i = 0; i < values.size(); ++i)
                ui::row(values[i].label, static_cast<int>(i) == selected);
            ui::hint("↑/↓ — выбор    Enter — подтвердить    Q — назад");
        });
        const auto key = ui::readKey();
        if (key == ui::Key::Quit)
            return nullptr;
        if (key == ui::Key::Up)
            selected = (selected + static_cast<int>(values.size()) - 1) % static_cast<int>(values.size());
        if (key == ui::Key::Down)
            selected = (selected + 1) % static_cast<int>(values.size());
        if (key == ui::Key::Enter)
            return &values[static_cast<std::size_t>(selected)];
    }
}

struct Choice {
    std::string label;
    int value;
};

void createOrder(OrderService& service, const MenuService& menu, JsonStorage& storage) {
    Order order = service.createOrder();
    for (;;) {
        const std::vector<Choice> actions{{"Добавить блюдо", 0}, {"Добавить напиток", 1},
                                          {"Состав заказа", 2},  {"Изменить количество / удалить", 3},
                                          {"Скидка", 4},         {"Оформить заказ", 5},
                                          {"Отменить", 6}};
        const auto* action = choose(actions, "НОВЫЙ ЗАКАЗ");
        if (!action || action->value == 6)
            return;
        if (action->value <= 1) {
            std::vector<Choice> items;
            for (const auto& item : menu.items()) {
                if ((action->value == 0) == item->isDish())
                    items.push_back({item->name() + " — " + money(item->price()), item->id()});
            }
            const auto* selected = choose(items, action->value == 0 ? "БЛЮДА" : "НАПИТКИ");
            if (!selected)
                continue;
            std::cout << "Количество (1–99): " << std::flush;
            int quantity = 0;
            if (std::cin >> quantity && quantity > 0 && quantity <= 99) {
                service.addItem(order, selected->value, quantity);
                storage.saveOrders(service.orders());
            } else {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "Введите целое число от 1 до 99.\n";
                pause();
            }
        } else if (action->value == 2) {
            showReceipt(order);
        } else if (action->value == 3) {
            std::vector<Choice> lines;
            for (std::size_t i = 0; i < order.lines().size(); ++i) {
                const auto& line = order.lines()[i];
                lines.push_back(
                    {line.item->name() + " × " + std::to_string(line.quantity), static_cast<int>(i)});
            }
            const auto* line = choose(lines, "ВЫБЕРИТЕ ПОЗИЦИЮ");
            if (line) {
                std::cout << "Новое количество (0 — удалить, 1–99): " << std::flush;
                int quantity = -1;
                if (std::cin >> quantity && quantity >= 0 && quantity <= 99) {
                    service.setQuantity(order, static_cast<std::size_t>(line->value), quantity);
                    storage.saveOrders(service.orders());
                } else {
                    std::cin.clear();
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                }
            }
        } else if (action->value == 4) {
            const std::vector<Choice> discounts{
                {"Без скидки", 0}, {"Процентная скидка", 1}, {"Фиксированная скидка", 2}};
            const auto* discount = choose(discounts, "СКИДКА");
            if (discount) {
                if (discount->value == 0)
                    service.setDiscount(order, std::make_unique<NoDiscount>());
                else {
                    std::cout << (discount->value == 1 ? "Процент (0–100): " : "Сумма в копейках: ")
                              << std::flush;
                    Money value = 0;
                    if (!(std::cin >> value)) {
                        std::cin.clear();
                        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                        std::cout << "Введите целое число.\n";
                        pause();
                        continue;
                    }
                    try {
                        if (discount->value == 1) {
                            if (value < 0 || value > 100)
                                throw std::invalid_argument("Процент скидки должен быть от 0 до 100");
                            service.setDiscount(order,
                                                std::make_unique<PercentDiscount>(static_cast<int>(value)));
                        } else
                            service.setDiscount(order, std::make_unique<FixedDiscount>(value));
                    } catch (const std::exception& e) {
                        std::cout << e.what() << '\n';
                        pause();
                    }
                }
            }
        } else if (action->value == 5) {
            if (order.lines().empty()) {
                std::cout << "Нельзя оформить пустой заказ.\n";
                pause();
                continue;
            }
            service.submit(order);
            storage.saveOrders(service.orders());
            showReceipt(order);
            return;
        }
    }
}

void browseOrders(OrderService& service, JsonStorage& storage, bool readyOnly) {
    std::vector<Choice> choices;
    for (const auto& order : service.orders()) {
        if ((order.state() == OrderState::Ready) == readyOnly)
            choices.push_back({"Заказ №" + std::to_string(order.id()) + " · " + statusName(order.state()) +
                                   " · " + money(order.total()),
                               order.id()});
    }
    const auto* selected = choose(choices, readyOnly ? "ГОТОВЫЕ ЗАКАЗЫ" : "ЗАКАЗЫ В ОЖИДАНИИ");
    if (!selected)
        return;
    auto* order = service.findOrder(selected->value);
    if (!order)
        return;
    if (readyOnly) {
        showReceipt(*order);
        return;
    }
    std::vector<Choice> actions{{"Показать состав и чек", 0}};
    if (order->state() == OrderState::Pending)
        actions.push_back({"Начать приготовление", 1});
    if (order->state() == OrderState::Preparing)
        actions.push_back({"Отметить готовым", 2});
    const auto* action = choose(actions, "ЗАКАЗ №" + std::to_string(order->id()));
    if (!action)
        return;
    if (action->value == 0)
        showReceipt(*order);
    else {
        const auto target = action->value == 1 ? OrderState::Preparing : OrderState::Ready;
        if (service.transition(*order, target))
            storage.saveOrders(service.orders());
        else {
            std::cout << "Недопустимый переход статуса.\n";
            pause();
        }
    }
}
}

int main() {
#if defined(_WIN32)
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    const HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(output, &mode))
        SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif
    using namespace cafe;
    try {
        JsonStorage storage("data/menu.json", "data/orders.json");
        MenuService menu(storage.loadMenu());
        OrderService orders(menu, storage.loadOrders());
        const std::vector<Choice> choices{
            {"Новый заказ", 0}, {"Ожидание", 1}, {"Готовые чеки", 2}, {"Выход", 3}};
        for (;;) {
            const auto* choice = choose(choices, "ГЛАВНОЕ МЕНЮ");
            if (!choice || choice->value == 3)
                break;
            if (choice->value == 0)
                createOrder(orders, menu, storage);
            else
                browseOrders(orders, storage, choice->value == 2);
        }
    } catch (const std::exception& e) {
        std::cerr << "Ошибка запуска: " << e.what() << '\n';
        return 1;
    }
    return 0;
}

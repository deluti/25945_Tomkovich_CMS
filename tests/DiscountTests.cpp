#include <gtest/gtest.h>

#include "services/DiscountStrategy.hpp"
using namespace cafe;

TEST(DiscountTests, NoDiscount) {
    NoDiscount discount;
    EXPECT_EQ(discount.calculate(10000), 0);
}

TEST(DiscountTests, PercentageDiscount) {
    PercentDiscount discount(15);
    EXPECT_EQ(discount.calculate(10100), 1515);
}

TEST(DiscountTests, FixedDiscount) {
    FixedDiscount discount(300);
    EXPECT_EQ(discount.calculate(1000), 300);
}

TEST(DiscountTests, CapsFixedDiscountAtSubtotal) {
    FixedDiscount discount(5000);
    EXPECT_EQ(discount.calculate(1200), 1200);
}

TEST(DiscountTests, RejectsNegativePercentage) {
    EXPECT_THROW(PercentDiscount(-1), std::invalid_argument);
}

TEST(DiscountTests, RejectsPercentageAboveOneHundred) {
    EXPECT_THROW(PercentDiscount(101), std::invalid_argument);
}

TEST(DiscountTests, RejectsNegativeFixedDiscount) {
    EXPECT_THROW(FixedDiscount(-1), std::invalid_argument);
}

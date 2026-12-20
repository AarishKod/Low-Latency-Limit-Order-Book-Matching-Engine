#include <catch2/catch_test_macros.hpp>
#include <type_traits>
#include <lob/types.hpp>
#include <lob/order_book.hpp>

using namespace limit_order_book;

TEST_CASE("cancel removes order from asks_") {
    OrderBook book;

    Order sellOrder1{
        .id = 1,
        .price = 10000,
        .quantity = 5,
        .side = Side::Sell,
        .type = OrderType::Limit
    };

    book.addOrder(sellOrder1);

    bool cancellation = book.cancel(1);

    REQUIRE(cancellation == true);
    REQUIRE(book.getAsks().empty());
}

TEST_CASE("cancel removes order from bids_") {
    OrderBook book;

    Order buyOrder{
        .id = 1,
        .price = 10000,
        .quantity = 3,
        .side = Side::Buy,
        .type = OrderType::Limit
    };

    book.addOrder(buyOrder);

    bool cancellation = book.cancel(1);
    
    REQUIRE(cancellation == true);
    REQUIRE(book.getBids().empty());
}

TEST_CASE("cancel for nonexistent order returns false") {
    OrderBook book;

    bool cancellation = book.cancel(1);
    REQUIRE(cancellation == false);
}

TEST_CASE("cancellation on partially filled order succeeds") {
    OrderBook book;

    Order buyOrder{
        .id = 1,
        .price = 10000,
        .quantity = 100,
        .side = Side::Buy,
        .type = OrderType::Limit,
    };

    Order sellOrder{
        .id = 2,
        .price = 10000,
        .quantity = 80,
        .side = Side::Sell,
        .type = OrderType::Limit,
    };

    book.addOrder(buyOrder);
    book.addOrder(sellOrder);

    REQUIRE(book.getBids()[10000].front().quantity == 20);

    bool cancellation = book.cancel(1);
    REQUIRE(cancellation == true);
    REQUIRE(book.getBids().empty());
}

TEST_CASE("cancelling a fully filled order returns false") {
    OrderBook book;

    Order buyOrder{
        .id = 1,
        .price = 10000,
        .quantity = 60,
        .side = Side::Buy,
        .type = OrderType::Limit
    };

    Order sellOrder{
        .id = 2,
        .price = 10000,
        .quantity = 60,
        .side = Side::Sell,
        .type = OrderType::Limit
    };

    book.addOrder(buyOrder);
    book.addOrder(sellOrder);

    bool cancellation = book.cancel(1);
    REQUIRE(cancellation == false);
}

TEST_CASE("cancelling same id twice, first should return true, second should return false") {
    OrderBook book;

    Order buyOrder{
        .id = 1,
        .price = 10000,
        .quantity = 60,
        .side = Side::Buy,
        .type = OrderType::Limit
    };

    book.addOrder(buyOrder);

    bool cancellation = book.cancel(1);
    bool cancellation2 = book.cancel(1);
    REQUIRE(cancellation == true);
    REQUIRE(cancellation2 == false);
}

TEST_CASE("cancelling last order at a price deletes that price level") {
    OrderBook book;

    Order buyOrder{
        .id = 1,
        .price = 10000,
        .quantity = 80,
        .side = Side::Buy,
        .type = OrderType::Limit
    };

    Order buyOrder1{
        .id = 2,
        .price = 10050,
        .quantity = 60,
        .side = Side::Buy,
        .type = OrderType::Limit,
    };

    book.addOrder(buyOrder);
    book.addOrder(buyOrder1);
    REQUIRE(book.getBids()[10000].size() == 1);
    REQUIRE(book.getBids()[10050].size() == 1);
    REQUIRE(book.getBids().size() == 2);

    book.cancel(1);

    REQUIRE_FALSE(book.getBids().contains(10000));
    REQUIRE(book.getBids()[10050].size() == 1);
    REQUIRE(book.getBids().size() == 1);

}
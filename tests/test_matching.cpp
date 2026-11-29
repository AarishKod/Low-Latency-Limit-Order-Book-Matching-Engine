#include <catch2/catch_test_macros.hpp>
#include <type_traits>
#include <lob/order_book.hpp>

using namespace limit_order_book;

TEST_CASE("have an order put for sale and and order bought at the same price") {
    OrderBook book;

    limit_order_book::Order sellOrder{
        .id = 1,
        .price = 10000,
        .quantity = 1,
        .side = limit_order_book::Side::Sell,
        .type = limit_order_book::OrderType::Limit
    };

    auto t1 = book.addOrder(sellOrder);

    REQUIRE(t1.empty());
    REQUIRE(book.bestAsk() == 10000);

    limit_order_book::Order buyOrder{
        .id = 2,
        .price = 10000,
        .quantity = 1,
        .side = limit_order_book::Side::Buy,
        .type = limit_order_book::OrderType::Limit
    };

    auto t2 = book.addOrder(buyOrder);

    REQUIRE(t2.size() == 1);
    REQUIRE(t2[0].aggressor == 2); // agressor is id of incoming order that mathches against resting order
    REQUIRE(t2[0].resting == 1);
    REQUIRE(t2[0].price == 10000);
    REQUIRE(t2[0].qty == 1);
}

TEST_CASE("sell into empty orderbook results in order being placed into asks_ list") {
    OrderBook book;
    Order order{
        .id = 1,
        .price = 10000,
        .quantity = 5,
        .side = limit_order_book::Side::Sell,
        .type = limit_order_book::OrderType::Limit
    };

    auto trades = book.addOrder(order);
    
    REQUIRE(trades.empty());
    REQUIRE(book.bestAsk() == 10000);
    REQUIRE(book.getAsks()[*book.bestAsk()].front().id == order.id);
    REQUIRE(book.getAsks()[*book.bestAsk()].front().price == order.price);
    REQUIRE(book.getAsks()[*book.bestAsk()].front().quantity == order.quantity);
    REQUIRE(book.getAsks()[*book.bestAsk()].front().side == order.side);
    REQUIRE(book.getAsks()[*book.bestAsk()].front().type == order.type);
}

TEST_CASE("buying into empty book, bestBid() should equal the buy price") {
    OrderBook book;
    Order order{
        .id = 1,
        .price = 10000,
        .quantity = 5,
        .side = Side::Buy,
        .type = OrderType::Limit
    };

    book.addOrder(order);
    REQUIRE(book.bestBid() == order.price);
}

TEST_CASE("Sweeping prices: sells of 5 @ 100, 5 @ 101, 5 @ 102, then a buy of 12 @ 102. Expect 3 trades: 5 @ 100, 5 @ 101, 2 @ 102. Then bestAsk() == 102") {

    OrderBook book;

    Order sellOrder1{
        .id = 1,
        .price = 10000,
        .quantity = 5,
        .side = Side::Sell,
        .type = OrderType::Limit
    };

    Order sellOrder2{
        .id = 2,
        .price = 10100,
        .quantity = 5,
        .side = Side::Sell,
        .type = OrderType::Limit
    };

    Order sellOrder3{
        .id = 3,
        .price = 10200,
        .quantity = 5,
        .side = Side::Sell,
        .type = OrderType::Limit
    };

    Order buyOrder{
        .id = 4,
        .price = 10200,
        .quantity = 12,
        .side = Side::Buy,
        .type = OrderType::Limit
    };

    auto t1 = book.addOrder(sellOrder1);
    auto t2 = book.addOrder(sellOrder2);
    auto t3 = book.addOrder(sellOrder3);
    auto t4 = book.addOrder(buyOrder);

    REQUIRE(t1.empty());
    REQUIRE(t2.empty());
    REQUIRE(t3.empty());
    REQUIRE(t4.size() == 3);
    REQUIRE(t4[0].aggressor == 4); REQUIRE(t4[0].resting == 1); REQUIRE(t4[0].price == 10000); REQUIRE(t4[0].qty == 5);
    REQUIRE(t4[1].aggressor == 4); REQUIRE(t4[1].resting == 2); REQUIRE(t4[1].price == 10100); REQUIRE(t4[1].qty == 5);
    REQUIRE(t4[2].aggressor == 4); REQUIRE(t4[2].resting == 3); REQUIRE(t4[2].price == 10200); REQUIRE(t4[2].qty == 2);
    REQUIRE(book.bestAsk() == 10200);
    REQUIRE(book.getAsks()[10200].front().quantity == 3);
    REQUIRE_FALSE(book.bestBid());

}

TEST_CASE("after a 1-for-1 match, bestAsk() has no value. This guards the erase logic.") {
    OrderBook book;
    Order sellOrder{
        .id = 3,
        .price = 10200,
        .quantity = 12,
        .side = Side::Sell,
        .type = OrderType::Limit
    };

    Order buyOrder{
        .id = 4,
        .price = 10200,
        .quantity = 12,
        .side = Side::Buy,
        .type = OrderType::Limit
    };

    book.addOrder(sellOrder);
    auto trades = book.addOrder(buyOrder);

    REQUIRE(trades[0].aggressor == 4);
    REQUIRE(trades[0].resting == 3);
    REQUIRE_FALSE(book.bestAsk());

}
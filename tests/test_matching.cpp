#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <random>
#include <type_traits>
#include <limit_order_book/order_book.hpp>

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

static Order limitOrder(OrderId id, Side side, Price price, Quantity quantity) {
    return Order{
        .id = id,
        .price = price,
        .quantity = quantity,
        .side = side,
        .type = OrderType::Limit
    };
}

TEST_CASE("incoming sell matches a resting buy 1-for-1, bestBid() has no value afterwards") {
    OrderBook book;
    book.addOrder(limitOrder(1, Side::Buy, 10000, 5));

    auto trades = book.addOrder(limitOrder(2, Side::Sell, 10000, 5));

    REQUIRE(trades.size() == 1);
    REQUIRE(trades[0].aggressor == 2);
    REQUIRE(trades[0].resting == 1);
    REQUIRE(trades[0].price == 10000);
    REQUIRE(trades[0].qty == 5);
    REQUIRE_FALSE(book.bestBid());
    REQUIRE_FALSE(book.bestAsk());
}

TEST_CASE("sweeping bids: incoming sell matches the highest bids first") {
    OrderBook book;
    book.addOrder(limitOrder(1, Side::Buy, 10200, 5));
    book.addOrder(limitOrder(2, Side::Buy, 10100, 5));
    book.addOrder(limitOrder(3, Side::Buy, 10000, 5));

    auto trades = book.addOrder(limitOrder(4, Side::Sell, 10000, 12));

    REQUIRE(trades.size() == 3);
    REQUIRE(trades[0].resting == 1); REQUIRE(trades[0].price == 10200); REQUIRE(trades[0].qty == 5);
    REQUIRE(trades[1].resting == 2); REQUIRE(trades[1].price == 10100); REQUIRE(trades[1].qty == 5);
    REQUIRE(trades[2].resting == 3); REQUIRE(trades[2].price == 10000); REQUIRE(trades[2].qty == 2);
    REQUIRE(book.bestBid() == 10000);
    REQUIRE(book.getBids()[10000].front().quantity == 3);
    REQUIRE_FALSE(book.bestAsk());
}

TEST_CASE("buy priced above the best ask trades at the resting ask price") {
    OrderBook book;
    book.addOrder(limitOrder(1, Side::Sell, 10000, 5));

    auto trades = book.addOrder(limitOrder(2, Side::Buy, 10500, 5));

    REQUIRE(trades.size() == 1);
    REQUIRE(trades[0].price == 10000);
}

TEST_CASE("sell priced below the best bid trades at the resting bid price") {
    OrderBook book;
    book.addOrder(limitOrder(1, Side::Buy, 10000, 5));

    auto trades = book.addOrder(limitOrder(2, Side::Sell, 9500, 5));

    REQUIRE(trades.size() == 1);
    REQUIRE(trades[0].price == 10000);
}

TEST_CASE("buy priced below the best ask does not trade and both orders rest") {
    OrderBook book;
    book.addOrder(limitOrder(1, Side::Sell, 10000, 5));

    auto trades = book.addOrder(limitOrder(2, Side::Buy, 9900, 5));

    REQUIRE(trades.empty());
    REQUIRE(book.bestBid() == 9900);
    REQUIRE(book.bestAsk() == 10000);
}

TEST_CASE("bestAsk() is the lowest ask and bestBid() is the highest bid regardless of insertion order") {
    OrderBook book;
    book.addOrder(limitOrder(1, Side::Sell, 10200, 1));
    book.addOrder(limitOrder(2, Side::Sell, 10000, 1));
    book.addOrder(limitOrder(3, Side::Sell, 10100, 1));
    book.addOrder(limitOrder(4, Side::Buy, 9700, 1));
    book.addOrder(limitOrder(5, Side::Buy, 9900, 1));
    book.addOrder(limitOrder(6, Side::Buy, 9800, 1));

    REQUIRE(book.bestAsk() == 10000);
    REQUIRE(book.bestBid() == 9900);
}

TEST_CASE("partial fill, incoming bigger: the remainder rests at the incoming order's price") {
    OrderBook book;
    book.addOrder(limitOrder(1, Side::Sell, 10000, 4));

    auto trades = book.addOrder(limitOrder(2, Side::Buy, 10000, 10));

    REQUIRE(trades.size() == 1);
    REQUIRE(trades[0].qty == 4);
    REQUIRE_FALSE(book.bestAsk());
    REQUIRE(book.bestBid() == 10000);
    REQUIRE(book.getBids()[10000].front().id == 2);
    REQUIRE(book.getBids()[10000].front().quantity == 6);
}

TEST_CASE("partial fill, resting bigger: the resting order is reduced and stays at the front") {
    OrderBook book;
    book.addOrder(limitOrder(1, Side::Sell, 10000, 10));

    auto trades = book.addOrder(limitOrder(2, Side::Buy, 10000, 4));

    REQUIRE(trades.size() == 1);
    REQUIRE(trades[0].qty == 4);
    REQUIRE_FALSE(book.bestBid());
    REQUIRE(book.bestAsk() == 10000);
    REQUIRE(book.getAsks()[10000].front().id == 1);
    REQUIRE(book.getAsks()[10000].front().quantity == 6);
}

TEST_CASE("buy stops at its limit price and the remainder rests as a bid") {
    OrderBook book;
    book.addOrder(limitOrder(1, Side::Sell, 10000, 5));
    book.addOrder(limitOrder(2, Side::Sell, 10100, 5));
    book.addOrder(limitOrder(3, Side::Sell, 10200, 5));

    auto trades = book.addOrder(limitOrder(4, Side::Buy, 10100, 12));

    REQUIRE(trades.size() == 2);
    REQUIRE(trades[0].price == 10000); REQUIRE(trades[0].qty == 5);
    REQUIRE(trades[1].price == 10100); REQUIRE(trades[1].qty == 5);
    REQUIRE(book.bestAsk() == 10200);
    REQUIRE(book.bestBid() == 10100);
    REQUIRE(book.getBids()[10100].front().quantity == 2);
}

TEST_CASE("buy larger than the whole ask side clears it and the remainder rests") {
    OrderBook book;
    book.addOrder(limitOrder(1, Side::Sell, 10000, 5));
    book.addOrder(limitOrder(2, Side::Sell, 10100, 5));
    book.addOrder(limitOrder(3, Side::Sell, 10200, 5));

    auto trades = book.addOrder(limitOrder(4, Side::Buy, 10200, 20));

    REQUIRE(trades.size() == 3);
    REQUIRE_FALSE(book.bestAsk());
    REQUIRE(book.bestBid() == 10200);
    REQUIRE(book.getBids()[10200].front().quantity == 5);
}

TEST_CASE("orders at the same price are matched first come, first served") {
    OrderBook book;
    book.addOrder(limitOrder(1, Side::Sell, 10000, 1));
    book.addOrder(limitOrder(2, Side::Sell, 10000, 1));

    auto t1 = book.addOrder(limitOrder(3, Side::Buy, 10000, 1));
    auto t2 = book.addOrder(limitOrder(4, Side::Buy, 10000, 1));

    REQUIRE(t1.size() == 1);
    REQUIRE(t1[0].resting == 1);
    REQUIRE(t2.size() == 1);
    REQUIRE(t2[0].resting == 2);
    REQUIRE_FALSE(book.bestAsk());
}

TEST_CASE("fill spanning two orders at one price leaves the second order's remainder at the front") {
    OrderBook book;
    book.addOrder(limitOrder(1, Side::Sell, 10000, 3));
    book.addOrder(limitOrder(2, Side::Sell, 10000, 3));

    auto trades = book.addOrder(limitOrder(3, Side::Buy, 10000, 4));

    REQUIRE(trades.size() == 2);
    REQUIRE(trades[0].resting == 1); REQUIRE(trades[0].qty == 3);
    REQUIRE(trades[1].resting == 2); REQUIRE(trades[1].qty == 1);
    REQUIRE(book.getAsks()[10000].size() == 1);
    REQUIRE(book.getAsks()[10000].front().id == 2);
    REQUIRE(book.getAsks()[10000].front().quantity == 2);
}

TEST_CASE("orders at the same price share one price level") {
    OrderBook book;
    book.addOrder(limitOrder(1, Side::Sell, 10000, 1));
    book.addOrder(limitOrder(2, Side::Sell, 10000, 1));

    REQUIRE(book.getAsks().size() == 1);
    REQUIRE(book.getAsks()[10000].size() == 2);
    REQUIRE(book.getAsks()[10000].front().id == 1);
    REQUIRE(book.getAsks()[10000].back().id == 2);
}

TEST_CASE("order with zero quantity produces no trades and is not added to the book") {
    OrderBook book;
    book.addOrder(limitOrder(1, Side::Sell, 10000, 5));

    auto buyTrades = book.addOrder(limitOrder(2, Side::Buy, 10000, 0));
    auto sellTrades = book.addOrder(limitOrder(3, Side::Sell, 9000, 0));

    REQUIRE(buyTrades.empty());
    REQUIRE(sellTrades.empty());
    REQUIRE_FALSE(book.bestBid());
    REQUIRE(book.getAsks().size() == 1);
    REQUIRE(book.getAsks()[10000].size() == 1);
    REQUIRE(book.getAsks()[10000].front().quantity == 5);
}

TEST_CASE("negative prices are ordered and matched correctly") {
    OrderBook book;
    book.addOrder(limitOrder(1, Side::Sell, -100, 5));
    book.addOrder(limitOrder(2, Side::Sell, -200, 5));
    book.addOrder(limitOrder(3, Side::Buy, -500, 5));
    book.addOrder(limitOrder(4, Side::Buy, -300, 5));

    REQUIRE(book.bestAsk() == -200);
    REQUIRE(book.bestBid() == -300);

    auto trades = book.addOrder(limitOrder(5, Side::Buy, -150, 5));

    REQUIRE(trades.size() == 1);
    REQUIRE(trades[0].resting == 2);
    REQUIRE(trades[0].price == -200);
    REQUIRE(book.bestAsk() == -100);
}

static std::uint64_t totalQuantity(const std::map<Price, std::list<Order>>& side) {
    std::uint64_t total = 0;
    for (const auto& [price, orders] : side) {
        for (const auto& order : orders) {
            total += order.quantity;
        }
    }
    return total;
}

static std::uint64_t totalQuantity(const std::map<Price, std::list<Order>, std::greater<Price>>& side) {
    std::uint64_t total = 0;
    for (const auto& [price, orders] : side) {
        for (const auto& order : orders) {
            total += order.quantity;
        }
    }
    return total;
}

TEST_CASE("random order flow never leaves the book crossed and never creates or loses quantity") {
    OrderBook book;
    std::mt19937 rng(12345);
    std::uniform_int_distribution<int> sideDist(0, 1);
    std::uniform_int_distribution<Price> priceDist(9900, 10100);
    std::uniform_int_distribution<Quantity> qtyDist(1, 20);

    for (OrderId id = 1; id <= 500; ++id) {
        Order order = limitOrder(id, sideDist(rng) ? Side::Buy : Side::Sell, priceDist(rng), qtyDist(rng));

        std::uint64_t bidsBefore = totalQuantity(book.getBids());
        std::uint64_t asksBefore = totalQuantity(book.getAsks());

        auto trades = book.addOrder(order);

        std::uint64_t filled = 0;
        for (const auto& trade : trades) {
            REQUIRE(trade.aggressor == id);
            REQUIRE(trade.qty > 0);
            if (order.side == Side::Buy) {
                REQUIRE(trade.price <= order.price);
            } else {
                REQUIRE(trade.price >= order.price);
            }
            filled += trade.qty;
        }
        REQUIRE(filled <= order.quantity);

        std::uint64_t bidsAfter = totalQuantity(book.getBids());
        std::uint64_t asksAfter = totalQuantity(book.getAsks());
        if (order.side == Side::Buy) {
            REQUIRE(asksAfter == asksBefore - filled);
            REQUIRE(bidsAfter == bidsBefore + (order.quantity - filled));
        } else {
            REQUIRE(bidsAfter == bidsBefore - filled);
            REQUIRE(asksAfter == asksBefore + (order.quantity - filled));
        }

        if (book.bestBid() && book.bestAsk()) {
            REQUIRE(*book.bestBid() < *book.bestAsk());
        }
    }
}

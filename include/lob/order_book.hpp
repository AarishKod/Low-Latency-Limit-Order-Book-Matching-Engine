#pragma once

#include <vector>
#include <optional>
#include <functional>
#include <map>
#include <list>
#include <unordered_map>

#include <lob/types.hpp>

namespace limit_order_book {

    class OrderBook {
        public:
            std::vector<Trade> addOrder(Order order) {
                std::vector<Trade> trades;
                if (order.side == Side::Sell) {
                    while (order.quantity > 0 && bestBid() >= order.price) {
                        if (bestBid()) {
                            Price best_bid = *bestBid();
                            Quantity qty;
                            if (bids_[best_bid].front().quantity >= order.quantity) {
                                bids_[best_bid].front().quantity -= order.quantity;
                                qty = order.quantity;
                                order.quantity = 0;
                            } else {
                                order.quantity -= bids_[best_bid].front().quantity;
                                qty = bids_[best_bid].front().quantity;
                                bids_[best_bid].front().quantity = 0;
                            }
                            Trade trade{
                                .aggressor = order.id,
                                .resting = bids_[best_bid].front().id,
                                .price = best_bid,
                                .qty = qty
                            };
                            trades.push_back(trade);
                            if (bids_[best_bid].front().quantity == 0) {
                                // bids_[best_bid].pop_front();
                                cancel(bids_[best_bid].front().id); // changed this line for test_cancel fix (bandaid)
                                if (bids_[best_bid].empty()) {
                                    bids_.erase(best_bid);
                                }
                            }
                        }
                    }
                    if (order.quantity > 0) {
                        asks_[order.price].push_back(order);
                        index_.insert({order.id, std::prev(asks_[order.price].end())});
                    }
                } else if (order.side == limit_order_book::Side::Buy) {
                    while (order.quantity > 0 && bestAsk() && bestAsk() <= order.price) {
                        if (bestAsk()) {
                            Price best_ask = *bestAsk();
                            Quantity qty;
                            if (asks_[best_ask].front().quantity >= order.quantity) {
                                qty = order.quantity;
                                asks_[best_ask].front().quantity -= order.quantity;
                                order.quantity = 0;
                            } else {
                                qty = asks_[best_ask].front().quantity;
                                order.quantity -= asks_[best_ask].front().quantity;
                                asks_[best_ask].front().quantity = 0;
                            }
                            Trade trade{
                                .aggressor = order.id,
                                .resting = asks_[best_ask].front().id,
                                .price = best_ask,
                                .qty = qty
                            };
                            trades.push_back(trade);
                            if (asks_[best_ask].front().quantity == 0) {
                                cancel(asks_[best_ask].front().id); // changed this line for fixing test_cancel (bandaid)
                                // asks_[best_ask].pop_front();
                                if (asks_[best_ask].empty()) {
                                    asks_.erase(best_ask);
                                }
                            }
                        }
                    }
                    if (order.quantity > 0) {
                        bids_[order.price].push_back(order);
                        index_.insert({order.id, std::prev(bids_[order.price].end())});
                    }
                }
                return trades;
            }
            std::optional<Price> bestBid() {
                if (bids_.size() > 0) {
                    auto it = bids_.begin();
                    return it->first;
                }
                return std::nullopt;
            }
            std::optional<Price> bestAsk() {
                if (asks_.size() > 0) {
                    auto it = asks_.begin();
                    return it->first;
                }
                return std::nullopt;
            }
            bool cancel(OrderId id) {
                std::unordered_map<OrderId, std::list<Order>::iterator>::iterator indexIterator = index_.find(id);
                if (indexIterator == index_.end()) {
                    return false;
                }
                std::list<Order>::iterator orderIterator = indexIterator->second;
                Price price = orderIterator->price;
                Side side = orderIterator->side;
                if (side == limit_order_book::Side::Buy) {
                    bids_[price].erase(orderIterator);
                    eraseIfEmpty(Side::Buy, price);
                } else if (side == limit_order_book::Side::Sell) {
                    asks_[price].erase(orderIterator);
                    eraseIfEmpty(Side::Sell, price);
                }
                index_.erase(indexIterator);
                return true;
            }
            std::map<Price, std::list<Order>> getAsks() {
                return asks_;
            }
            std::map<Price, std::list<Order>, std::greater<Price>> getBids() {
                return bids_;
            }
        private:
            void eraseIfEmpty(Side side, Price price) {
                if (side == Side::Buy) {
                    if (bids_[price].empty()) {
                        bids_.erase(price);
                    }
                } else if (side == Side::Sell) {
                    if (asks_[price].empty()) {
                        asks_.erase(price);
                    }
                }
            }
            std::map<Price, std::list<Order>, std::greater<Price>> bids_;
            std::map<Price, std::list<Order>> asks_;
            std::unordered_map<OrderId, std::list<Order>::iterator> index_;
    };
}
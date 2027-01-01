#include "economy/market.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

#include "economy/economy.hpp"
#include "ship/station_storage.hpp"

namespace {

constexpr double kTwoPi = 6.283185307179586;
constexpr double kPriceDriftPeriod = 900.0;
constexpr double kPriceDriftAmplitude = 0.04;
constexpr int kNpcQuoteLevels = 3;

int npc_base_quantity(item_kind kind) {
    switch (kind) {
    case item_kind::ore: return 60;
    case item_kind::refined: return 30;
    case item_kind::salvage: return 20;
    case item_kind::artifact: return 5;
    case item_kind::probe: return 20;
    case item_kind::drone: return 5;
    case item_kind::implant: return 4;
    case item_kind::weapon: return 3;
    case item_kind::blueprint: return 1;
    }
    return 1;
}

double quote_phase(scene_id station, int index) {
    uint32_t h = (static_cast<uint32_t>(station) + 1u) * 2654435761u;
    h ^= (static_cast<uint32_t>(index) + 1u) * 2246822519u;
    return static_cast<double>(h % 6283u) / 1000.0;
}

void push_order(market_state& state, bool npc, order_side side,
                scene_id station, const std::string& item_id, int price,
                int quantity) {
    market_order order;
    order.id = state.next_order_id++;
    order.npc = npc;
    order.side = side;
    order.station = station;
    order.item_id = item_id;
    order.price = price;
    order.quantity = quantity;
    order.expires_at = state.clock + kMarketOrderLifetimeSeconds;
    state.orders.push_back(std::move(order));
}

void seed_npc_quotes(market_state& state, scene_id station) {
    state.orders.erase(
        std::remove_if(state.orders.begin(), state.orders.end(),
                       [station](const market_order& order) {
                           return order.npc && order.station == station;
                       }),
        state.orders.end());
    const item_def* items = item_catalog();
    const int count = item_catalog_size();
    for (int i = 0; i < count; i++) {
        const item_def& item = items[i];
        const double phase = quote_phase(station, i);
        const double drift = kPriceDriftAmplitude
            * sin(state.clock * (kTwoPi / kPriceDriftPeriod) + phase);
        const double mid = std::max(
            double(item.buy_price) * (1.0 + drift), 1.0);
        const int center = std::max(1, static_cast<int>(std::lround(mid)));
        const int step = std::max(1, center / 40);
        const int base_quantity = npc_base_quantity(item.kind);
        for (int level = 0; level < kNpcQuoteLevels; level++) {
            const int offset = step * (level + 1);
            const int bid = std::max(1, center - offset);
            const int ask = std::max(center + offset, bid + 1);
            const int quantity = base_quantity * (level + 1);
            push_order(state, true, order_side::buy, station, item.id,
                       bid, quantity);
            push_order(state, true, order_side::sell, station, item.id,
                       ask, quantity);
        }
    }
}

void refund_order(const market_order& order, station_storage& storage,
                  int& aurels) {
    if (order.npc || order.quantity <= 0) {
        return;
    }
    if (order.side == order_side::buy) {
        aurels += order.price * order.quantity;
    } else {
        storage.add_cargo(order.station, order.item_id.c_str(),
                          order.quantity);
    }
}

void append_history(market_state& state, market_trade&& trade) {
    state.history.push_back(std::move(trade));
    if (state.history.size() > kMarketTradeHistoryLimit) {
        state.history.erase(state.history.begin(),
                            state.history.begin()
                                + static_cast<std::ptrdiff_t>(
                                    state.history.size()
                                    - kMarketTradeHistoryLimit));
    }
}

void record_trade(market_state& state, scene_id station,
                  const std::string& item_id, order_side side, int price,
                  int quantity) {
    if (quantity <= 0) {
        return;
    }
    market_trade trade;
    trade.timestamp = state.clock;
    trade.station = station;
    trade.side = side;
    trade.kind = market_trade_kind::item;
    trade.item_id = item_id;
    trade.price = price;
    trade.quantity = quantity;
    append_history(state, std::move(trade));
}

bool match_book(market_state& state, station_storage& storage, int& aurels,
                const reputation_state& reputation, scene_id station,
                const std::string& item_id) {
    bool traded = false;
    for (int guard = 0; guard < 4096; guard++) {
        int best_buy = -1;
        int best_sell = -1;
        for (int i = 0; i < static_cast<int>(state.orders.size()); i++) {
            const market_order& order = state.orders[i];
            if (order.station != station || order.item_id != item_id
                || order.quantity <= 0) {
                continue;
            }
            if (order.side == order_side::buy) {
                if (best_buy < 0
                    || order.price > state.orders[best_buy].price
                    || (order.price == state.orders[best_buy].price
                        && order.id < state.orders[best_buy].id)) {
                    best_buy = i;
                }
            } else if (best_sell < 0
                       || order.price < state.orders[best_sell].price
                       || (order.price == state.orders[best_sell].price
                           && order.id < state.orders[best_sell].id)) {
                best_sell = i;
            }
        }
        if (best_buy < 0 || best_sell < 0) {
            break;
        }
        market_order& buy = state.orders[best_buy];
        market_order& sell = state.orders[best_sell];
        if (buy.price < sell.price || (buy.npc && sell.npc)) {
            break;
        }
        const int quantity = std::min(buy.quantity, sell.quantity);
        const int price = buy.id < sell.id ? buy.price : sell.price;
        if (!buy.npc) {
            const int improvement = (buy.price - price) * quantity;
            if (improvement > 0) {
                aurels += improvement;
            }
            storage.add_cargo(station, item_id.c_str(), quantity);
            record_trade(state, station, item_id, order_side::buy, price,
                         quantity);
        }
        if (!sell.npc) {
            const int proceeds = price * quantity;
            aurels += proceeds
                - market_tax(proceeds, reputation_sales_tax_permille(
                                           reputation, station));
            record_trade(state, station, item_id, order_side::sell, price,
                         quantity);
        }
        buy.quantity -= quantity;
        sell.quantity -= quantity;
        const bool remove_buy = buy.quantity <= 0;
        const bool remove_sell = sell.quantity <= 0;
        traded = true;
        if (best_buy > best_sell) {
            if (remove_buy) {
                state.orders.erase(state.orders.begin() + best_buy);
            }
            if (remove_sell) {
                state.orders.erase(state.orders.begin() + best_sell);
            }
        } else {
            if (remove_sell) {
                state.orders.erase(state.orders.begin() + best_sell);
            }
            if (remove_buy) {
                state.orders.erase(state.orders.begin() + best_buy);
            }
        }
    }
    return traded;
}

}

void market_record_repair(market_state& state, scene_id station,
                          const char* ship_name, int cost) {
    if (cost <= 0) {
        return;
    }
    market_trade trade;
    trade.timestamp = state.clock;
    trade.station = station;
    trade.side = order_side::buy;
    trade.kind = market_trade_kind::repair;
    trade.item_id = ship_name ? ship_name : "SHIP";
    trade.price = cost;
    trade.quantity = 1;
    append_history(state, std::move(trade));
}

int market_fee(int value, int fee_permille) {
    if (value <= 0 || fee_permille <= 0) {
        return 0;
    }
    return static_cast<int>(
        (static_cast<long long>(value) * fee_permille + 500) / 1000);
}

int market_tax(int value, int tax_permille) {
    if (value <= 0 || tax_permille <= 0) {
        return 0;
    }
    return static_cast<int>(
        (static_cast<long long>(value) * tax_permille + 500) / 1000);
}

void market_state_init(market_state& state) {
    state.orders.clear();
    state.seeded_stations.clear();
    state.history.clear();
    state.next_order_id = 1;
    state.clock = 0.0;
    state.npc_refresh_at = kNpcQuoteRefreshSeconds;
}

void market_ensure_station(market_state& state, scene_id station) {
    if (std::find(state.seeded_stations.begin(), state.seeded_stations.end(),
                  station) != state.seeded_stations.end()) {
        return;
    }
    if (state.seeded_stations.empty()) {
        state.npc_refresh_at = state.clock + kNpcQuoteRefreshSeconds;
    }
    state.seeded_stations.push_back(station);
    seed_npc_quotes(state, station);
}

bool market_update(market_state& state, station_storage& storage, int& aurels,
                   const reputation_state& reputation, double dt) {
    return market_advance(state, storage, aurels, reputation, dt);
}

bool market_advance(market_state& state, station_storage& storage,
                    int& aurels, const reputation_state& reputation,
                    double seconds) {
    if (seconds <= 0.0) {
        return false;
    }
    state.clock += seconds;
    bool changed = false;
    for (size_t i = 0; i < state.orders.size();) {
        const market_order& order = state.orders[i];
        if (!order.npc && order.expires_at <= state.clock) {
            refund_order(order, storage, aurels);
            state.orders.erase(state.orders.begin() + i);
            changed = true;
        } else {
            i++;
        }
    }
    if (state.seeded_stations.empty()
        || state.clock < state.npc_refresh_at) {
        return changed;
    }
    state.npc_refresh_at = state.clock + kNpcQuoteRefreshSeconds;
    for (scene_id station : state.seeded_stations) {
        seed_npc_quotes(state, station);
    }
    std::vector<std::pair<scene_id, std::string>> player_pairs;
    for (const market_order& order : state.orders) {
        if (order.npc) {
            continue;
        }
        const std::pair<scene_id, std::string> key {
            order.station, order.item_id };
        if (std::find(player_pairs.begin(), player_pairs.end(), key)
            == player_pairs.end()) {
            player_pairs.push_back(key);
        }
    }
    for (const auto& entry : player_pairs) {
        if (match_book(state, storage, aurels, reputation, entry.first,
                       entry.second)) {
            changed = true;
        }
    }
    return changed;
}

bool market_can_trade_now(const market_state& state,
                          const station_storage& storage, int aurels,
                          scene_id station, const char* item_id,
                          order_side side, int quantity,
                          const reputation_state& reputation) {
    const item_def* item = find_item(item_id);
    if (!item || quantity <= 0 || quantity > 1000000) {
        return false;
    }
    if (reputation_refuses_service(reputation, faction_for_station(station))) {
        return false;
    }
    const market_quote quote = market_quote_for(state, station, item_id);
    if (side == order_side::buy) {
        if (quote.ask_price <= 0 || quantity > quote.ask_quantity) {
            return false;
        }
        return static_cast<long long>(aurels)
            >= static_cast<long long>(quote.ask_price) * quantity;
    }
    if (quote.bid_price <= 0 || quantity > quote.bid_quantity) {
        return false;
    }
    return storage.cargo_count(station, item->id) >= quantity;
}

bool market_trade_now(market_state& state, station_storage& storage,
                      int& aurels, scene_id station, const char* item_id,
                      order_side side, int quantity,
                      const reputation_state& reputation) {
    if (!market_can_trade_now(state, storage, aurels, station, item_id,
                              side, quantity, reputation)) {
        return false;
    }
    const item_def* item = find_item(item_id);
    const std::string id = item->id;
    const market_quote quote = market_quote_for(state, station, id.c_str());
    const int price =
        side == order_side::buy ? quote.ask_price : quote.bid_price;

    if (side == order_side::buy) {
        aurels -= price * quantity;
        int remaining = quantity;
        for (size_t i = 0; i < state.orders.size() && remaining > 0;) {
            market_order& order = state.orders[i];
            if (order.station != station || order.item_id != id
                || order.side != order_side::sell || order.price != price
                || order.quantity <= 0) {
                i++;
                continue;
            }
            const int take = std::min(remaining, order.quantity);
            order.quantity -= take;
            remaining -= take;
            if (!order.npc) {
                const int proceeds = price * take;
                aurels += proceeds
                    - market_tax(proceeds, reputation_sales_tax_permille(
                                               reputation, station));
                record_trade(state, station, id, order_side::sell, price,
                             take);
            }
            if (order.quantity <= 0) {
                state.orders.erase(state.orders.begin() + i);
            } else {
                i++;
            }
        }
        if (remaining > 0) {
            return false;
        }
        storage.add_cargo(station, id.c_str(), quantity);
        record_trade(state, station, id, order_side::buy, price, quantity);
        return true;
    }

    if (!storage.remove_cargo(station, id.c_str(), quantity)) {
        return false;
    }
    int remaining = quantity;
    for (size_t i = 0; i < state.orders.size() && remaining > 0;) {
        market_order& order = state.orders[i];
        if (order.station != station || order.item_id != id
            || order.side != order_side::buy || order.price != price
            || order.quantity <= 0) {
            i++;
            continue;
        }
        const int take = std::min(remaining, order.quantity);
        order.quantity -= take;
        remaining -= take;
        if (!order.npc) {
            aurels += (order.price - price) * take;
            storage.add_cargo(station, id.c_str(), take);
            record_trade(state, station, id, order_side::buy, price, take);
        }
        if (order.quantity <= 0) {
            state.orders.erase(state.orders.begin() + i);
        } else {
            i++;
        }
    }
    if (remaining > 0) {
        return false;
    }
    const int proceeds = price * quantity;
    aurels += proceeds
        - market_tax(proceeds, reputation_sales_tax_permille(
                                  reputation, station));
    record_trade(state, station, id, order_side::sell, price, quantity);
    return true;
}

bool market_can_place(const market_state& state, const station_storage& storage,
                      int aurels, scene_id station, const char* item_id,
                      order_side side, int price, int quantity,
                      const reputation_state& reputation) {
    (void)state;
    const item_def* item = find_item(item_id);
    if (!item || price <= 0 || quantity <= 0 || quantity > 1000000) {
        return false;
    }
    if (reputation_refuses_service(reputation, faction_for_station(station))) {
        return false;
    }
    const long long value = static_cast<long long>(price) * quantity;
    if (value > 1000000000LL) {
        return false;
    }
    const int fee = market_fee(
        static_cast<int>(value),
        reputation_broker_fee_permille(reputation, station));
    if (aurels < fee) {
        return false;
    }
    if (side == order_side::buy) {
        return static_cast<long long>(aurels) >= value + fee;
    }
    return storage.cargo_count(station, item->id) >= quantity;
}

bool market_place_order(market_state& state, station_storage& storage,
                        int& aurels, scene_id station, const char* item_id,
                        order_side side, int price, int quantity,
                        const reputation_state& reputation) {
    if (!market_can_place(state, storage, aurels, station, item_id,
                          side, price, quantity, reputation)) {
        return false;
    }
    const item_def* item = find_item(item_id);
    market_ensure_station(state, station);
    const int value = price * quantity;
    const int fee = market_fee(
        value, reputation_broker_fee_permille(reputation, station));
    if (side == order_side::buy) {
        aurels -= value + fee;
    } else {
        if (!storage.remove_cargo(station, item->id, quantity)) {
            return false;
        }
        aurels -= fee;
    }
    push_order(state, false, side, station, item->id, price, quantity);
    match_book(state, storage, aurels, reputation, station, item->id);
    return true;
}

bool market_cancel_order(market_state& state, station_storage& storage,
                         int& aurels, scene_id station, uint32_t order_id) {
    for (size_t i = 0; i < state.orders.size(); i++) {
        const market_order& order = state.orders[i];
        if (order.id != order_id || order.npc || order.station != station) {
            continue;
        }
        refund_order(order, storage, aurels);
        state.orders.erase(state.orders.begin() + i);
        return true;
    }
    return false;
}

market_quote market_quote_for(const market_state& state, scene_id station,
                              const char* item_id) {
    market_quote quote;
    if (!item_id) {
        return quote;
    }
    for (const market_order& order : state.orders) {
        if (order.station != station || order.item_id != item_id
            || order.quantity <= 0) {
            continue;
        }
        if (order.side == order_side::buy) {
            if (order.price > quote.bid_price) {
                quote.bid_price = order.price;
                quote.bid_quantity = order.quantity;
            } else if (order.price == quote.bid_price) {
                quote.bid_quantity += order.quantity;
            }
        } else {
            if (quote.ask_price == 0 || order.price < quote.ask_price) {
                quote.ask_price = order.price;
                quote.ask_quantity = order.quantity;
            } else if (order.price == quote.ask_price) {
                quote.ask_quantity += order.quantity;
            }
        }
    }
    return quote;
}

std::vector<const market_order*> market_player_orders(
    const market_state& state, scene_id station) {
    std::vector<const market_order*> orders;
    for (const market_order& order : state.orders) {
        if (!order.npc && order.station == station && order.quantity > 0) {
            orders.push_back(&order);
        }
    }
    return orders;
}

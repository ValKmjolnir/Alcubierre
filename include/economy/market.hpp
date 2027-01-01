#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "reputation/reputation.hpp"
#include "scenes/scene_id.hpp"

class station_storage;

enum class order_side {
    buy,
    sell
};

struct market_order {
    uint32_t id = 0;
    bool npc = false;
    order_side side = order_side::buy;
    scene_id station = scene_id::station;
    std::string item_id;
    int price = 0;
    int quantity = 0;
    double expires_at = 0.0;
};

enum class market_trade_kind {
    item,
    repair
};

struct market_trade {
    double timestamp = 0.0;
    scene_id station = scene_id::station;
    order_side side = order_side::buy;
    market_trade_kind kind = market_trade_kind::item;
    std::string item_id;
    int price = 0;
    int quantity = 0;
};

struct market_state {
    std::vector<market_order> orders;
    std::vector<scene_id> seeded_stations;
    std::vector<market_trade> history;
    uint32_t next_order_id = 1;
    double clock = 0.0;
    double npc_refresh_at = 0.0;
};

constexpr size_t kMarketTradeHistoryLimit = 16;

void market_record_repair(market_state& state, scene_id station,
                          const char* ship_name, int cost);

struct market_quote {
    int bid_price = 0;
    int bid_quantity = 0;
    int ask_price = 0;
    int ask_quantity = 0;
};

constexpr int kMarketBrokerFeePercent = 3;
constexpr int kMarketSalesTaxPercent = 2;
constexpr double kMarketOrderLifetimeSeconds = 7.0 * 24.0 * 3600.0;
constexpr double kNpcQuoteRefreshSeconds = 60.0;

int market_fee(int value, int fee_permille);
int market_tax(int value, int tax_permille);

void market_state_init(market_state& state);
void market_ensure_station(market_state& state, scene_id station);
bool market_update(market_state& state, station_storage& storage, int& aurels,
                   const reputation_state& reputation, double dt);
bool market_advance(market_state& state, station_storage& storage,
                    int& aurels, const reputation_state& reputation,
                    double seconds);

bool market_can_trade_now(const market_state& state,
                          const station_storage& storage, int aurels,
                          scene_id station, const char* item_id,
                          order_side side, int quantity,
                          const reputation_state& reputation);
bool market_trade_now(market_state& state, station_storage& storage,
                      int& aurels, scene_id station, const char* item_id,
                      order_side side, int quantity,
                      const reputation_state& reputation);
bool market_can_place(const market_state& state, const station_storage& storage,
                      int aurels, scene_id station, const char* item_id,
                      order_side side, int price, int quantity,
                      const reputation_state& reputation);
bool market_place_order(market_state& state, station_storage& storage,
                        int& aurels, scene_id station, const char* item_id,
                        order_side side, int price, int quantity,
                        const reputation_state& reputation);
bool market_cancel_order(market_state& state, station_storage& storage,
                         int& aurels, scene_id station, uint32_t order_id);

market_quote market_quote_for(const market_state& state, scene_id station,
                              const char* item_id);
std::vector<const market_order*> market_player_orders(const market_state& state,
                                                      scene_id station);

#include "trading/Messages.hpp"
#include "trading/OrderConnector.hpp"

#include "catch2/catch_all.hpp"

#include <atomic>
#include <thread>
#include <vector>

using namespace cmf;

namespace
{
constexpr TradingEngineId ENGINE = 7;
constexpr uint32_t        INSTR  = 42;
}

TEST_CASE("OrderConnector - send and poll single order", "[OrderConnector]")
{
    OrderConnector conn(ENGINE);

    OrderMessage sent = make_new_order(ENGINE, 1, INSTR, Side::Buy,
                                       1'170'000'000LL, 10, 12345);
    conn.sendOrder(sent);

    OrderMessage got;
    REQUIRE(conn.pollOrder(got));
    REQUIRE(got.type == MessageType::NewOrder);
    REQUIRE(got.order_id == 1);
    REQUIRE(got.instrument_id == INSTR);
    REQUIRE(got.side == Side::Buy);
    REQUIRE(got.price == 1'170'000'000LL);
    REQUIRE(got.size == 10);
    REQUIRE(got.timestamp_ns == 12345);
}

TEST_CASE("OrderConnector - ack roundtrip fires onAck callback",
          "[OrderConnector]")
{
    OrderConnector conn(ENGINE);

    bool ack_called = false;
    OrderMessage received_ack;
    conn.onAck([&](const OrderMessage& m) {
        ack_called = true;
        received_ack = m;
    });

    OrderMessage sent = make_new_order(ENGINE, 99, INSTR, Side::Sell,
                                       2'000'000'000LL, 5, 1);
    conn.sendOrder(sent);

    OrderMessage popped;
    REQUIRE(conn.pollOrder(popped));
    conn.sendAck(make_ack(popped, 2));

    conn.pollResponses();

    REQUIRE(ack_called);
    REQUIRE(received_ack.type == MessageType::OrderAck);
    REQUIRE(received_ack.status == OrderStatus::Acked);
    REQUIRE(received_ack.order_id == 99);
    REQUIRE(received_ack.timestamp_ns == 2);
}

TEST_CASE("OrderConnector - cancelOrder helper produces correct message",
          "[OrderConnector]")
{
    OrderConnector conn(ENGINE);
    conn.cancelOrder(123, INSTR, Side::Buy, 999);

    OrderMessage got;
    REQUIRE(conn.pollOrder(got));
    REQUIRE(got.type == MessageType::CancelOrder);
    REQUIRE(got.order_id == 123);
    REQUIRE(got.trading_engine_id == ENGINE);
    REQUIRE(got.timestamp_ns == 999);
}

TEST_CASE("OrderConnector - modifyOrder helper produces correct message",
          "[OrderConnector]")
{
    OrderConnector conn(ENGINE);
    conn.modifyOrder(55, INSTR, Side::Sell, 3'000'000'000LL, 20, 777);

    OrderMessage got;
    REQUIRE(conn.pollOrder(got));
    REQUIRE(got.type == MessageType::ModifyOrder);
    REQUIRE(got.order_id == 55);
    REQUIRE(got.price == 3'000'000'000LL);
    REQUIRE(got.size == 20);
}

TEST_CASE("OrderConnector - routing of Fill and Reject to correct callbacks",
          "[OrderConnector]")
{
    OrderConnector conn(ENGINE);
    int ack_count = 0, fill_count = 0, reject_count = 0;

    conn.onAck   ([&](const OrderMessage&) { ++ack_count;    });
    conn.onFill  ([&](const OrderMessage&) { ++fill_count;   });
    conn.onReject([&](const OrderMessage&) { ++reject_count; });

    OrderMessage base = make_new_order(ENGINE, 1, INSTR, Side::Buy,
                                       1'000'000'000LL, 100, 0);
    conn.sendAck(make_ack(base, 1));
    conn.sendFill(make_fill(base, 40, 1'000'000'000LL, 2));
    conn.sendReject(make_reject(base, RejectReason::InvalidPrice, 3));

    conn.pollResponses();

    REQUIRE(ack_count == 1);
    REQUIRE(fill_count == 1);
    REQUIRE(reject_count == 1);
}

TEST_CASE("OrderConnector - partial fill marks PartiallyFilled status",
          "[OrderConnector]")
{
    OrderMessage base = make_new_order(ENGINE, 1, INSTR, Side::Buy,
                                       1'000'000'000LL, 100, 0);
    OrderMessage partial = make_fill(base, 30, 1'000'000'000LL, 1);
    REQUIRE(partial.status == OrderStatus::PartiallyFilled);
    REQUIRE(partial.fill_qty == 30);
    REQUIRE(partial.size == 70);

    OrderMessage full = make_fill(base, 100, 1'000'000'000LL, 1);
    REQUIRE(full.status == OrderStatus::Filled);
    REQUIRE(full.size == 0);
}

TEST_CASE("OrderConnector - high-volume FIFO preservation", "[OrderConnector]")
{
    OrderConnector conn(ENGINE);
    constexpr std::size_t N = 50'000;

    std::vector<OrderId> received_order_ids;
    received_order_ids.reserve(N);
    conn.onAck([&](const OrderMessage& m) {
        received_order_ids.push_back(m.order_id);
    });

    std::atomic<bool> done{false};
    std::thread backtest([&] {
        OrderMessage msg;
        std::size_t processed = 0;
        while (processed < N)
        {
            if (conn.pollOrder(msg))
            {
                conn.sendAck(make_ack(msg, 0));
                ++processed;
            }
        }
        done.store(true, std::memory_order_release);
    });

    for (std::size_t i = 0; i < N; ++i)
    {
        OrderMessage msg = make_new_order(ENGINE, static_cast<OrderId>(i + 1),
                                          INSTR, Side::Buy, 1, 1, 0);
        conn.sendOrder(msg);
        conn.pollResponses();
    }

    while (!done.load(std::memory_order_acquire) ||
           received_order_ids.size() < N)
    {
        conn.pollResponses();
    }

    backtest.join();
    conn.close();

    REQUIRE(received_order_ids.size() == N);
    for (std::size_t i = 0; i < N; ++i)
        REQUIRE(received_order_ids[i] == static_cast<OrderId>(i + 1));
}

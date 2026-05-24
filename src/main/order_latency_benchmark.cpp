#include "common/NaiveTimer.hpp"
#include "trading/Messages.hpp"
#include "trading/OrderConnector.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <vector>

using namespace cmf;

namespace
{

NanoTime now_ns() noexcept
{
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

void run_backtest_side(OrderConnector& conn, std::atomic<bool>& done)
{
    OrderMessage msg;
    while (!done.load(std::memory_order_acquire))
    {
        if (conn.pollOrder(msg))
        {
            conn.sendAck(make_ack(msg, now_ns()));
        }
    }
    while (conn.pollOrder(msg))
    {
        conn.sendAck(make_ack(msg, now_ns()));
    }
}

std::size_t percentile_idx(std::size_t n, double p) noexcept
{
    auto i = static_cast<std::size_t>(p * static_cast<double>(n));
    return std::min(i, n - 1);
}

} // namespace

int main(int argc, char* argv[])
{
    std::size_t orders = 100'000;
    if (argc >= 2) orders = static_cast<std::size_t>(std::stoull(argv[1]));

    constexpr TradingEngineId ENGINE_ID = 1;
    OrderConnector connector(ENGINE_ID);

    std::vector<NanoTime> latencies;
    latencies.reserve(orders);
    std::atomic<std::size_t> acks_received{0};

    connector.onAck([&](const OrderMessage& m) {
        latencies.push_back(now_ns() - m.timestamp_ns);
        acks_received.fetch_add(1, std::memory_order_relaxed);
    });

    std::atomic<bool> done{false};
    std::thread backtest_thread([&] { run_backtest_side(connector, done); });

    NaiveTimer timer;
    for (std::size_t i = 0; i < orders; ++i)
    {
        OrderMessage msg = make_new_order(
            ENGINE_ID,
            static_cast<OrderId>(i + 1),
            42,
            Side::Buy,
            static_cast<ScaledPrice>(1'170'000'000) + static_cast<ScaledPrice>(i),
            10,
            now_ns());
        connector.sendOrder(msg);

        connector.pollResponses();
    }

    while (acks_received.load(std::memory_order_acquire) < orders)
    {
        connector.pollResponses();
    }

    const double elapsed = timer.elapsed_seconds();
    done.store(true, std::memory_order_release);
    connector.close();
    backtest_thread.join();

    std::sort(latencies.begin(), latencies.end());
    const std::size_t n = latencies.size();
    const NanoTime lat_min = latencies.front();
    const NanoTime lat_max = latencies.back();
    NanoTime sum = 0;
    for (auto x : latencies) sum += x;
    const double mean = static_cast<double>(sum) / static_cast<double>(n);
    const NanoTime p50 = latencies[percentile_idx(n, 0.50)];
    const NanoTime p90 = latencies[percentile_idx(n, 0.90)];
    const NanoTime p99 = latencies[percentile_idx(n, 0.99)];

    std::printf("=== Order round-trip latency benchmark ===\n");
    std::printf("Orders sent      : %zu\n", orders);
    std::printf("Acks received    : %zu\n", acks_received.load());
    std::printf("Wall-clock time  : %.3f s\n", elapsed);
    std::printf("Throughput       : %.0f orders/s\n",
                static_cast<double>(orders) / elapsed);
    std::printf("Latency min      : %lld ns\n", static_cast<long long>(lat_min));
    std::printf("Latency mean     : %.0f ns\n", mean);
    std::printf("Latency p50      : %lld ns\n", static_cast<long long>(p50));
    std::printf("Latency p90      : %lld ns\n", static_cast<long long>(p90));
    std::printf("Latency p99      : %lld ns\n", static_cast<long long>(p99));
    std::printf("Latency max      : %lld ns\n", static_cast<long long>(lat_max));
    return 0;
}

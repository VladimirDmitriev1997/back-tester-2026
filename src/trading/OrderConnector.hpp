#pragma once

#include "Messages.hpp"
#include "common/LockFreeQueue.hpp"

#include <cstddef>
#include <functional>

namespace cmf
{

class OrderConnector
{
  public:
    using ResponseCallback = std::function<void(const OrderMessage&)>;

    explicit OrderConnector(TradingEngineId engine_id) noexcept;

    OrderConnector(const OrderConnector&) = delete;
    OrderConnector& operator=(const OrderConnector&) = delete;
    OrderConnector(OrderConnector&&) = delete;
    OrderConnector& operator=(OrderConnector&&) = delete;

    [[nodiscard]] TradingEngineId engine_id() const noexcept { return engine_id_; }

    void sendOrder(const OrderMessage& msg);
    void cancelOrder(OrderId order_id, uint32_t instrument_id, Side side,
                     NanoTime timestamp_ns);
    void modifyOrder(OrderId order_id, uint32_t instrument_id, Side side,
                     ScaledPrice new_price, uint32_t new_size,
                     NanoTime timestamp_ns);

    void onAck(ResponseCallback cb)    { on_ack_    = std::move(cb); }
    void onFill(ResponseCallback cb)   { on_fill_   = std::move(cb); }
    void onReject(ResponseCallback cb) { on_reject_ = std::move(cb); }

    std::size_t pollResponses(std::size_t max_messages = 1024);

    [[nodiscard]] bool pollOrder(OrderMessage& out);
    void sendAck(const OrderMessage& ack);
    void sendFill(const OrderMessage& fill);
    void sendReject(const OrderMessage& rej);

    void close() noexcept;

  private:
    TradingEngineId engine_id_;
    LockFreeQueue<OrderMessage> outbound_;
    LockFreeQueue<OrderMessage> inbound_;
    ResponseCallback on_ack_;
    ResponseCallback on_fill_;
    ResponseCallback on_reject_;
};

} // namespace cmf

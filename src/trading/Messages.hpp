#pragma once

#include "common/BasicTypes.hpp"

#include <cstdint>

namespace cmf
{

using TradingEngineId = uint32_t;

enum class MessageType : uint8_t
{
    NewOrder,
    CancelOrder,
    ModifyOrder,
    OrderAck,
    OrderFill,
    OrderReject,
};

enum class OrderStatus : uint8_t
{
    Pending,
    Acked,
    PartiallyFilled,
    Filled,
    Cancelled,
    Rejected,
};

enum class RejectReason : uint16_t
{
    None,
    UnknownOrder,
    InvalidPrice,
    InvalidSize,
    InstrumentNotFound,
    EngineNotFound,
    Other,
};

struct alignas(64) OrderMessage
{
    OrderId         order_id          = 0;
    ScaledPrice     price             = 0;
    NanoTime        timestamp_ns      = 0;

    uint32_t        instrument_id     = 0;
    TradingEngineId trading_engine_id = 0;
    uint32_t        size              = 0;
    uint32_t        fill_qty          = 0;

    RejectReason    reject_reason     = RejectReason::None;
    Side            side              = Side::None;

    MessageType     type              = MessageType::NewOrder;
    OrderStatus     status            = OrderStatus::Pending;
};

[[nodiscard]] OrderMessage make_new_order(TradingEngineId engine,
                                          OrderId order_id,
                                          uint32_t instrument_id,
                                          Side side,
                                          ScaledPrice price,
                                          uint32_t size,
                                          NanoTime timestamp_ns) noexcept;

[[nodiscard]] OrderMessage make_cancel_order(TradingEngineId engine,
                                             OrderId order_id,
                                             uint32_t instrument_id,
                                             Side side,
                                             NanoTime timestamp_ns) noexcept;

[[nodiscard]] OrderMessage make_modify_order(TradingEngineId engine,
                                             OrderId order_id,
                                             uint32_t instrument_id,
                                             Side side,
                                             ScaledPrice new_price,
                                             uint32_t new_size,
                                             NanoTime timestamp_ns) noexcept;

[[nodiscard]] OrderMessage make_ack(const OrderMessage& src,
                                    NanoTime timestamp_ns) noexcept;

[[nodiscard]] OrderMessage make_fill(const OrderMessage& src,
                                     uint32_t fill_qty,
                                     ScaledPrice fill_price,
                                     NanoTime timestamp_ns) noexcept;

[[nodiscard]] OrderMessage make_reject(const OrderMessage& src,
                                       RejectReason reason,
                                       NanoTime timestamp_ns) noexcept;

} // namespace cmf

#include "Messages.hpp"

namespace cmf
{

OrderMessage make_new_order(TradingEngineId engine, OrderId order_id,
                            uint32_t instrument_id, Side side,
                            ScaledPrice price, uint32_t size,
                            NanoTime timestamp_ns) noexcept
{
    OrderMessage m;
    m.type = MessageType::NewOrder;
    m.status = OrderStatus::Pending;
    m.trading_engine_id = engine;
    m.order_id = order_id;
    m.instrument_id = instrument_id;
    m.side = side;
    m.price = price;
    m.size = size;
    m.timestamp_ns = timestamp_ns;
    return m;
}

OrderMessage make_cancel_order(TradingEngineId engine, OrderId order_id,
                               uint32_t instrument_id, Side side,
                               NanoTime timestamp_ns) noexcept
{
    OrderMessage m;
    m.type = MessageType::CancelOrder;
    m.status = OrderStatus::Pending;
    m.trading_engine_id = engine;
    m.order_id = order_id;
    m.instrument_id = instrument_id;
    m.side = side;
    m.timestamp_ns = timestamp_ns;
    return m;
}

OrderMessage make_modify_order(TradingEngineId engine, OrderId order_id,
                               uint32_t instrument_id, Side side,
                               ScaledPrice new_price, uint32_t new_size,
                               NanoTime timestamp_ns) noexcept
{
    OrderMessage m;
    m.type = MessageType::ModifyOrder;
    m.status = OrderStatus::Pending;
    m.trading_engine_id = engine;
    m.order_id = order_id;
    m.instrument_id = instrument_id;
    m.side = side;
    m.price = new_price;
    m.size = new_size;
    m.timestamp_ns = timestamp_ns;
    return m;
}

OrderMessage make_ack(const OrderMessage& src, NanoTime timestamp_ns) noexcept
{
    OrderMessage m = src;
    m.type = MessageType::OrderAck;
    m.status = OrderStatus::Acked;
    m.timestamp_ns = timestamp_ns;
    return m;
}

OrderMessage make_fill(const OrderMessage& src, uint32_t fill_qty,
                       ScaledPrice fill_price, NanoTime timestamp_ns) noexcept
{
    OrderMessage m = src;
    m.type = MessageType::OrderFill;
    m.fill_qty = fill_qty;
    m.price = fill_price;
    m.size = (src.size > fill_qty) ? (src.size - fill_qty) : 0u;
    m.status = (m.size == 0) ? OrderStatus::Filled : OrderStatus::PartiallyFilled;
    m.timestamp_ns = timestamp_ns;
    return m;
}

OrderMessage make_reject(const OrderMessage& src, RejectReason reason,
                         NanoTime timestamp_ns) noexcept
{
    OrderMessage m = src;
    m.type = MessageType::OrderReject;
    m.status = OrderStatus::Rejected;
    m.reject_reason = reason;
    m.timestamp_ns = timestamp_ns;
    return m;
}

} // namespace cmf

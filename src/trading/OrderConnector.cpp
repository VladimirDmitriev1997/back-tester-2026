#include "OrderConnector.hpp"

namespace cmf
{

OrderConnector::OrderConnector(TradingEngineId engine_id) noexcept
    : engine_id_(engine_id)
{
}

void OrderConnector::sendOrder(const OrderMessage& msg)
{
    outbound_.push(msg);
}

void OrderConnector::cancelOrder(OrderId order_id, uint32_t instrument_id,
                                 Side side, NanoTime timestamp_ns)
{
    outbound_.push(make_cancel_order(engine_id_, order_id, instrument_id, side,
                                     timestamp_ns));
}

void OrderConnector::modifyOrder(OrderId order_id, uint32_t instrument_id,
                                 Side side, ScaledPrice new_price,
                                 uint32_t new_size, NanoTime timestamp_ns)
{
    outbound_.push(make_modify_order(engine_id_, order_id, instrument_id, side,
                                     new_price, new_size, timestamp_ns));
}

bool OrderConnector::pollOrder(OrderMessage& out)
{
    if (outbound_.empty())
        return false;
    return outbound_.pop([&](OrderMessage&& m) { out = m; });
}

void OrderConnector::sendAck(const OrderMessage& ack)     { inbound_.push(ack);  }
void OrderConnector::sendFill(const OrderMessage& fill)   { inbound_.push(fill); }
void OrderConnector::sendReject(const OrderMessage& rej)  { inbound_.push(rej);  }

std::size_t OrderConnector::pollResponses(std::size_t max_messages)
{
    std::size_t processed = 0;
    while (processed < max_messages && !inbound_.empty())
    {
        const bool popped = inbound_.pop([&](OrderMessage&& m) {
            switch (m.type)
            {
                case MessageType::OrderAck:
                    if (on_ack_) on_ack_(m);
                    break;
                case MessageType::OrderFill:
                    if (on_fill_) on_fill_(m);
                    break;
                case MessageType::OrderReject:
                    if (on_reject_) on_reject_(m);
                    break;
                default:
                    break;
            }
        });
        if (!popped) break;
        ++processed;
    }
    return processed;
}

void OrderConnector::close() noexcept
{
    outbound_.close();
    inbound_.close();
}

} // namespace cmf

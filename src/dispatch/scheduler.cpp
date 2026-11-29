#include "dispatch/scheduler.hpp"

#include <stdexcept>

namespace dispatch {

Scheduler::Scheduler(warehouse::Inventory& inventory,
                     std::unique_ptr<DispatchPolicy> policy,
                     audit::Trace& trace)
    : inventory_(inventory), policy_(std::move(policy)), trace_(trace) {
    if (!policy_) {
        throw std::invalid_argument("dispatch policy cannot be null");
    }
}

const warehouse::Inventory& Scheduler::inventory() const {
    return inventory_;
}

const audit::Trace& Scheduler::trace() const {
    return trace_;
}

DispatchDecision Scheduler::submit(const warehouse::Order& order) {
    //订单数量合法性）
    if (order.quantity <= 0) {
        return {false, order.id, "", "订单数量非法"};
    }
    //取候选站
    const auto candidates = inventory_.available_for(order);
    if (candidates.empty()) {
        return {false, order.id, "", "无候选，派单失败"};
    }
    //策略选站（只选，不改状态）
    const auto chosen = policy_->select(order, candidates);
    if (!chosen) {
        return {false, order.id, "", "策略未选出站点"};
    }
    //候选站点非法
    if (!inventory_.reserve(order, *chosen)) {
        return {false, order.id, "", "占站失败"};
    }
    //追加trace
    trace_.append("DISPATCH " + order.id + " " + *chosen);
    //派单成功，返回结果
    return {true, order.id, *chosen, "派单成功"};
}

std::vector<DispatchDecision> Scheduler::submit_all(
    const std::vector<warehouse::Order>& orders) {
    //初始化返回数组
    std::vector<DispatchDecision> results;
    //提取预留空间
    results.reserve(orders.size());
    //遍历传入的vec得到单次订单信息
    for (const auto& order : orders) {
    //调用sub得到订单信息并追加
        results.push_back(submit(order));
    }
    return results;
}

bool Scheduler::complete(const std::string& station_id,
                         const std::string& order_id,
                         std::string& failure_reason) {
    //校验订单完成
    if (!inventory_.finish(station_id, order_id)) {
        failure_reason = "站点不存在、不忙或订单不匹配";
        return false;
    }
    //追加trace
    trace_.append("COMPLETE " + order_id + " " + station_id);
    return true;
}

}  // namespace dispatch

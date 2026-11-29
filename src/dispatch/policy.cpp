#include "dispatch/policy.hpp"

#include <stdexcept>

namespace dispatch {
namespace {

class PriorityPolicy final : public DispatchPolicy {
public:
    std::string name() const override;
    std::optional<std::string> select(
        const warehouse::Order& order,
        const std::vector<warehouse::PickStation>& candidates) const override;
};

class StockPolicy final : public DispatchPolicy {
public:
    std::string name() const override;
    std::optional<std::string> select(
        const warehouse::Order& order,
        const std::vector<warehouse::PickStation>& candidates) const override;
};

}  // namespace

std::unique_ptr<DispatchPolicy> make_policy(const std::string& name) {
    //创建返回priority策略智能指针
   if (name == "priority") {
        return std::make_unique<PriorityPolicy>();
    }
    //创建返回stock策略智能指针
    if (name == "stock") {
        return std::make_unique<StockPolicy>();
    }
    //未知输入不做操作
    return nullptr;
}

std::string PriorityPolicy::name() const { return "priority"; }

std::optional<std::string> PriorityPolicy::select(
    const warehouse::Order& order,
    const std::vector<warehouse::PickStation>& candidates) const {
    (void)order;
    //候选不为空
    if (candidates.empty()){
        return std::nullopt;
    }
    //选择首项候选
    return candidates.front().id;
}

std::string StockPolicy::name() const { return "stock"; }

std::optional<std::string> StockPolicy::select(
    const warehouse::Order& order,
    const std::vector<warehouse::PickStation>& candidates) const {
    (void)order;
    //候选不为空
    if (candidates.empty()){
        return std::nullopt;
    }
    //库存最多，id最小
    auto candi_id = candidates.front().id;
    auto candi_S = candidates.front().stock;
    for (const auto& a:candidates){
        if (candi_S < a.stock || (candi_S == a.stock && candi_id > a.id)){
            candi_S = a.stock;
            candi_id = a.id;
        }
    }
    return candi_id;
}

}  // namespace dispatch

#include "warehouse/domain.hpp"
#include <cctype>
#include <stdexcept>

namespace warehouse {

void Inventory::add_station(const std::string& station_id, int stock) {
    //站点ID不得为空字符串
    if(station_id.empty()){
        throw std::invalid_argument("id为空");
    }
    //转换id首尾字符为无符号字符
    const auto Sid_first = static_cast<unsigned char>(station_id.front());
    const auto Sid_last  = static_cast<unsigned char>(station_id.back());
    //不得包含首尾空白字符
    if(std::isspace(Sid_first) != 0 || std::isspace(Sid_last) != 0){
        throw std::invalid_argument("首尾字符非法");
    }
    //库存必须 ≥0
    else if (stock < 0){
        throw std::invalid_argument("库存小于0");
    }
    //重复注册已存在的站点 ID 必须抛出 std::invalid_argument
    if (stations_.count(station_id) != 0)
        throw std::invalid_argument("站点已存在");
    //添加站点，此时机器人默认idle，订单为空
    stations_.emplace(station_id,PickStation{station_id,stock,RobotState::idle,""});     
}

std::optional<PickStation> Inventory::station(
    const std::string& station_id) const {
    //站点id存在
    auto pick = stations_.find(station_id);
    if (pick != stations_.end()){
        return pick->second;
    }
    else{
         return std::nullopt;
    }
}

std::vector<PickStation> Inventory::stations() const {
    //站点信息vector
    std::vector<PickStation> allsta;
    //遍历所有站点，将信息追加到vector
    for (const auto &sta:stations_){
        allsta.push_back(sta.second);
    }
    return allsta;
}

std::vector<PickStation> Inventory::available_for(const Order& order) const {
    std::vector<PickStation> candista;
    //订单数据合法性
    if (order.id.empty() || order.sku.empty() || order.quantity <= 0) {
        return candista;
    }
    //id,sku合法
    const auto Orid_first = static_cast<unsigned char>(order.id.front());
    const auto Orid_last  = static_cast<unsigned char>(order.id.back());
    const auto sku_first = static_cast<unsigned char>(order.sku.front());
    const auto sku_last  = static_cast<unsigned char>(order.sku.back());
    if(std::isspace(Orid_first) != 0 || std::isspace(Orid_last) != 0 || std::isspace(sku_first) != 0 || std::isspace(sku_last) != 0){
        return candista;
    }
    //添加合法候选站点
    for (const auto &sta:stations_){
        if (sta.second.stock >= order.quantity && sta.second.robot_state == RobotState::idle){
            candista.push_back(sta.second);
        }
    }
    return candista;
}

bool Inventory::reserve(const Order& order, const std::string& station_id) {
    //0订单
    if (order.quantity <= 0) {
    return false;
    }
    //调用函数获取候选站点(函数内已经包含了订order合法性检查)
    const auto candidates = available_for(order);
    //失败派单
    if (candidates.size() == 0){
        return false;
    }
    //检查站点是否候选
    for (auto &sta : candidates){
        //命中
        if (sta.id == station_id){
            //修改被派单站点数据
            auto it = stations_.find(station_id);
            if (it != stations_.end()){
                it->second.stock -= order.quantity;
                it->second.robot_state = RobotState::busy;
                it->second.current_order_id = order.id;
                return true;
            }
        }
    }
    return false;
}

bool Inventory::finish(const std::string& station_id,
                       const std::string& order_id) {
    //查找目标站点存在,机器人状态busy,id一致
    auto sta = stations_.find(station_id);
    if (sta != stations_.end() && sta->second.robot_state == RobotState::busy && sta->second.current_order_id == order_id){
        sta->second.robot_state = RobotState::idle;
        sta->second.current_order_id = "";
        return true;
    }
    return false;
}

}  // namespace warehouse

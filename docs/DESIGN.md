# 设计与调试记录

## 1. 命名空间与类职责

| 层 | 核心类 / 入口 | 职责 |
|---|---|---|
| `warehouse` | `Inventory`、`PickStation` | 站点注册、站点查询、按订单生成候选、原子 reserve、完成校验与释放占用（库存不恢复）；维护库存、机器人状态和当前订单。 |
| `dispatch` | `DispatchPolicy`、`PriorityPolicy`、`StockPolicy`、`Scheduler` | 策略接口与两种实现；`Scheduler` 串起“取候选 → 选站 → 扣库存 → 记 Trace”的流程，并校验完成请求。 |
| `audit` | `Trace` | 按顺序保存派单/完成事件，供测试和演示读取。 |
| 应用层 | `app::normalize_sku`、`app::valid_station_id`、`app::valid_order_id`、`app::run` | 输入规范化、ID 合法性校验、演示入口。 |
| ROS 适配 | `warehouse_dispatch` 包的 `dispatcher_node`、`simulator_node` | 订阅 `ORDER`/`COMPLETE`/`WAIT` 文本事件，调用核心库，发布六条调度结果；不重新实现业务规则。 |

依赖方向是单向的：

```text
app ──────► dispatch ──────► warehouse
 │              └──────────► audit
 └─────────────────────────► warehouse / audit

ros2_ws ─────► warehouse / dispatch / audit（仅公共头）
```

箭头表示“依赖/调用”，不表示数据反向流动；`warehouse` 不依赖上层，`audit` 也不调用调度器。

- `warehouse` 只依赖 C++ 标准库，不引用 `dispatch`、`audit`、`app` 或 ROS 头文件。
- `audit` 只依赖标准库。
- `dispatch` 可以依赖 `warehouse` 和 `audit`，不能反向依赖应用层或 ROS。
- `app` 可以使用全部核心公共接口；ROS 节点也只通过核心公共头调用业务逻辑。
- 本地 CMake 的核心库 target 为 `aim_oop_core`；`ros2_ws` 的包把同一批核心源文件编为 `warehouse_core`。两者内容一致，不是两套实现。

## 2. priority 与 stock 策略的差异

两种策略使用相同的候选条件：站点必须 `idle`，且 `stock >= quantity`；候选按站点 ID 字典序排列。差别只在“从候选中选哪一个”：

- `priority`：直接选候选列表第一项，即站点 ID 字典序最小的合格站点。
- `stock`：选库存最大的合格站点；库存相同时选 ID 字典序较小的站点。

同一初始状态、同一订单会选出不同站点。下面两次运行都从该初始状态开始：

```text
初始状态：
S1：stock = 1，idle
S2：stock = 2，idle
订单：O1，quantity = 1
```

- 使用 `priority`：候选为 `[S1, S2]`，取第一项，派给 `S1`，Trace 为 `DISPATCH O1 S1`。
- 使用 `stock`：S2 库存 2 大于 S1 的 1，派给 `S2`，Trace 为 `DISPATCH O1 S2`。

这说明策略只影响“选哪个合格站点”，不会改变候选资格，也不会绕过库存检查。

## 3. 状态转换

| 操作 | 库存 | 机器人状态 | 当前订单 ID | Trace |
|---|---|---|---|---|
| 派单成功 | 选中站点库存减去 `quantity`，结果不小于 0 | 从 `idle` 变为 `busy` | 记录该订单 ID | 追加 `DISPATCH O S` |
| 完成成功 | 不恢复、不扣减，保持不变 | 从 `busy` 变为 `idle` | 清空 | 追加 `COMPLETE O S` |
| 派单失败 | 所有站点保持不变 | 保持不变 | 保持不变 | 不追加任何事件 |
| 重复完成 | 保持不变 | 保持 `idle` | 保持为空 | 不追加任何事件 |

完成成功必须同时满足：站点存在、站点处于 `busy`、站点当前订单与请求订单完全一致。任一条件不满足都按失败处理，且失败路径不修改库存、机器人状态、当前订单，也不写 Trace。

## 4. Q4 调试证据

### 4.1 复现输入

`src/debug/main.cpp` 使用固定的站点和订单：

```text
S1：初始库存 3，idle
S2：初始库存 5，idle

O1：quantity = 2
O2：quantity = 6
O3：quantity = 1
```

执行顺序为：`submit(O1, 2)`、`submit(O2, 6)`、`complete(first.station_id)`、`submit(O3, 1)`。

### 4.2 初始错误输出

```text
S1 no -1 yes 0
```

字段含义：O1 被派到 `S1`；O2 被拒绝（`no`）；但 S2 的库存被改成 `-1`；O3 被接受（`yes`）；完成 O1 后 S1 库存为 `0`。

### 4.3 根因

旧实现先在候选站点上执行 `item.second -= quantity`，然后才判断 `item.second < 0`。因此库存不足的 O2 虽然最终返回失败，S2 的库存已经被扣成 `-1`，失败路径不再是“无副作用”。同时旧实现没有校验 `quantity <= 0`，也没有在扣减前比较 `stock < quantity`；它只把“扣完是否为负”当作库存检查，既不能保证失败原子性，也覆盖不了数量边界。

### 4.4 修复前后的逻辑差异

修复前（示意）：

```cpp
for (auto& item : stock_) {
    if (busy_[item.first]) continue;
    item.second -= quantity;              // 先改库存
    if (item.second < 0) {                // 只检查扣完是否为负
        return {false, "", "insufficient stock"};
    }
    busy_[item.first] = true;
    current_[item.first] = order_id;
    return {true, item.first, ""};
}
```

修复后：

```cpp
if (quantity <= 0) {
    return {false, "", "invalid quantity"};
}
for (auto& item : stock_) {
    if (busy_[item.first]) continue;
    if (item.second < quantity) {         // 扣减前检查是否充足
        return {false, "", "insufficient stock"};
    }
    item.second -= quantity;              // 检查通过后才改库存
    busy_[item.first] = true;
    current_[item.first] = order_id;
    return {true, item.first, ""};
}
```

修复后，候选站点库存不足时直接拒绝且不改状态；`quantity` 为 0 或负数时也在进入扣减前拒绝。

### 4.5 修复后输出

```text
S1 no 5 yes 0
```

O2 被拒绝后 S2 仍为 `5`，O3 派到 S1，S1 的 `1` 扣成 `0`。

## 5. 修复前输出记录

本仓库的 Q4 修复与 Q1 合并在提交 `bddd1ec` 中，没有单独保留“只含原始 Q4”的提交。按题面要求，在此手工记录原始状态：

```text
修复前：S1 no -1 yes 0
修复后：S1 no 5 yes 0
```

原始输出的问题在于 `-1`：O2 本应被拒绝且不改变 S2 的库存，但旧代码先扣减、后判断，导致失败请求污染了状态。修复后 `no` 与 `5` 同时成立，说明拒绝路径保持了库存不变。

## 6. 边界验证记录

以下各项用临时探针运行当前 `LegacyDispatcher` 的同一套逻辑（探针不提交），输入中的库存均为初始值：

| 场景 | 输入 | 预期 | 实际 |
|---|---|---|---|
| 库存不足，且不扫描后续站点 | S1 stock=1 idle，S2 stock=5 idle，订单 qty=2 | 拒绝；S1 仍 stock=1、idle | 拒绝，S1 stock=1、idle |
| 库存恰好等于数量 | S1 stock=2 idle，订单 qty=2 | 接受 S1；stock=0、busy | 接受 S1，stock=0、busy |
| 跳过忙碌站点 | S1 stock=1 busy，S2 stock=2 idle，订单 qty=1 | 接受 S2 | 接受 S2 |
| 数量为 0 | S1 stock=1 idle，订单 qty=0 | 拒绝；S1 仍 stock=1、idle | 拒绝，状态不变 |
| 数量为负 | S1 stock=1 idle，订单 qty=-1 | 拒绝；S1 仍 stock=1、idle | 拒绝，状态不变 |
| 所有站点忙碌 | S1、S2 均 busy，订单 qty=1 | 拒绝；两站状态不变 | 拒绝，状态不变 |
| 完成后不恢复库存 | S1 stock=2，完成订单后 stock=2；再以 qty=1 派单 | 第二次可接受，stock=1 | 接受，stock=1 |

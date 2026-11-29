# AIM 2627 C++ OOP Coursework 02

仓库拣货机器人任务分配系统。全部任务规格见 [Problem.pdf](Problem.pdf)，本 README 只负责本地启动。

```bash
cmake -S . -B build
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
./build/debug_task
```

## 修改范围

- 可以修改：`include/`、`src/`、`README.md`、`docs/`。
- 不要修改：`tests/`、`tools/`、`.github/`、`CMakeLists.txt`、`Problem.pdf`。
- `src/debug/main.cpp` 是 Q4 的独立调试任务；不要通过绕开缺陷的输出方式得分。

## ROS 2 演示

ROS 2 部分在 `ros2_ws/` 中独立构建，复用 `include/` 和 `src/` 的核心实现。课程使用 ROS 2 Jazzy，演示不依赖硬件。命令见题面 Q2。

## 文档交付

Q5 的两份文档已完成：`docs/README.md` 记录本地/ROS 2 构建运行、六条预期输出与故障排查；`docs/DESIGN.md` 记录命名空间职责、策略对比、状态转换表、Q4 调试证据与边界验证。

## Agent 会话归档

允许并鼓励合理使用 AI 辅助开发，但必须保留可核对的过程记录。参照 Python CW 与 C++ Assessment 01，本作业使用 Agent Session Commit（AgentLedger）v0.1.5。

在个人学生仓库根目录配置，不要在教师完整目录或其他项目中安装：

```bash
python -m venv .venv-agent-session-commit
source .venv-agent-session-commit/bin/activate
python -m pip install --index-url https://pypi.org/simple 'agent-session-commit[pre-commit]==0.1.5'
agent-session-commit install --pre-commit
agent-session-commit status
```

每次正常 `git commit` 后，post-commit hook 会把新增 AI 会话打包到 `.agent-sessions/bundles/` 并 amend 到同一提交。`.agent-sessions/bundles/` 必须提交；`.agent-sessions/source/` 与 `.venv-agent-session-commit/` 已忽略。没有使用 AI 时，在 README 末尾明确声明并提供开发记录。

提交前检查：

```bash
git rev-parse HEAD
git show --stat HEAD -- .agent-sessions/
```

## AI 使用与开发过程

本节记录 AI 工具、帮助范围、未采纳的建议、验证方式，以及 `.agent-sessions/bundles/` 中的归档位置；记录不完整之处在第 8 节说明。

- 仓库：`D:\cpp_opp_cw20904788`（AIM 2627 C++ OOP CW2）
- 记录时间：2026-11-29
- 可核对材料：git 历史（`10f3e4d`、`bddd1ec`）、`.agent-sessions/bundles/` 中的会话归档、本文件第 7、8 节列出的命令

## 1. 声明

**本作业使用了 AI 辅助。** 工具为 **DeepSeek Harness（DSH）编码代理**，以对话方式在本地仓库上工作。

AI 的作用限于：讲解题面与接口语义、审查本人代码并指出缺陷、在临时目录中构建并运行测试、**两处代码改动**——`src/app/cli.cpp` 中的 `normalize_sku`，以及 `src/dispatch/scheduler.cpp` 中 `Scheduler::inventory()` / `trace()` 两个只读访问器的定义（均由 AI 修改，经本人确认后采纳），以及**整理 Q5 文档**——`docs/README.md` 与 `docs/DESIGN.md` 的结构、命令、表格和措辞由 AI 起草或改写，本人核对内容并对最终提交负责。Q1 的库存、策略、调度、Trace 实现，Q4 的缺陷修复，以及 ROS 2 部分均为本人编写或题目原有代码。

AI 没有修改 `tests/`、`tools/`、`CMakeLists.txt`、`ros2_ws/`；Q5 文档由 AI 协助整理（见 4.7）。提交 `bddd1ec` 除归档包外只改动了 `src/` 下的 6 个源文件，其中 AI 直接写入的为 `src/app/cli.cpp` 的 `normalize_sku` 与 `src/dispatch/scheduler.cpp` 的两个访问器定义；Q5 文档的整理发生在此后，将随下一次提交入库。

本人对提交内容的正确性负责，AI 的输出均经过运行验证后才被采纳（见第 6 节）。

## 2. 工具与环境

| 工具 | 版本 / 位置 | 用途 |
|---|---|---|
| DeepSeek Harness（DSH） | 本地 CLI 会话 | 对话式编程助手 |
| agent-session-commit | 0.1.5（仓库内 venv） | post-commit 钩子，自动归档 AI 会话 |
| pre-commit | 4.7.0（仓库内 venv） | 钩子运行框架 |
| zstandard | 0.25.0（仓库内 venv） | 读取 DSH 的 zstd 压缩会话日志 |
| CMake | 4.5.0-rc2 | 构建 |
| MinGW g++ | `D:\msys2\ucrt64\bin\g++.exe`，C++17 | 编译 |
| Python | 3.12.10 | `tools/validate_structure.py`、会话日志解析 |

AI 会话钩子的安装方式：`agent-session-commit install --pre-commit`，代理选 `DeepSeek Harness`，来源 `C:\Users\25610\.dsh`，工作目录为本仓库。此后每次 `git commit` 成功，post-commit 钩子会把本仓库的会话增量打包进 `.agent-sessions/bundles/*.tar.gz`，并用 `--amend` 并入刚完成的提交。

## 3. 会话清单

本仓库在 DSH 中先后产生 10 条会话，其中 5 条保留在归档中，5 条已按本人要求删除（原因见第 8 节）。

| 会话 ID | 时间（2026） | 轮数 | 主题 | AI 是否写仓库文件 | 记录状态 |
|---|---|---|---|---|---|
| `9da9b5c7` | 11-28 03:55 | 5 | 初次浏览作业 | 无 | 日志已删除 |
| `eeb06e66` | 11-28 04:18 | 1 | 重复会话（复制产生） | 无 | 日志已删除 |
| `17de0a5d` | 11-28 04:15 起 | 13 | 只读熟悉、AI 钩子配置、会话清理、本声明 | 提交前复核写 `src/dispatch/scheduler.cpp`（补访问器）与 `README.md`（声明更新）；此前 2 次试探写入被系统拒绝 | 当前会话；18:39 快照在归档内 |
| `e571ab6c` | 11-28 21:52 | 11 | Q1 实现 | 未知 | 日志已删除 |
| `f0b06fe0` | 11-29 04:47 | 23 | Q1 实现 | 未知 | 日志已删除 |
| `6e60fee5` | 11-29 05:03 | 24 | Q1 实现 | 未知 | 日志已删除 |
| `59bce21c` | 11-29 06:48 | 28 | Q1 接口语义逐条问答 | 无 | 在归档内 |
| `d4efe9e8` | 11-29 06:49 | 20 | Q1 首轮代码审查 | 写 `_review_probe.cpp`（临时探针，已删除） | 在归档内 |
| `66d61cbf` | 11-29 07:44 | 7 | 检测 Q1、修 `normalize_sku`、复核 Q4 | 修改 `src/app/cli.cpp` | 在归档内 |
| `451b45dd` | 11-29 07:52 | 3 | ROS 2 / Q2 验证 | 写 `_extract.py`（临时文件，已清理，未提交） | 在归档内 |

## 4. AI 的具体帮助

### 4.1 只读讲解（`17de0a5d`、`59bce21c`）

通读 `Problem.pdf` 与全部源码后，AI 讲解了五个模块的分值、领域规则（候选站、原子派单、完成三条件、失败无副作用）、Q1 各接口的语义（如 `reserve` 为何由 `Scheduler` 传入站点、`finish` 必须自校验、`Trace` 只在成功时写入），以及 priority 与 stock 策略的差异。这一段没有任何代码改动。

### 4.2 代码审查（`d4efe9e8`）

对本人第一版 Q1 实现逐函数审查，指出：`add_station` 的插入语句写在循环内、`station()` 缺少 `return`、`reserve()` 中 `else` 分支位置错误、`finish()` 用 `||` 连接条件、以及 `std::optional` 返回 `nullptr` 等问题。AI 只指出问题，修改全部由本人完成。

### 4.3 检测与首轮代码修改（`66d61cbf`）

在临时副本中构建后，`public_tests` 崩溃（`0xc0000409`）。AI 定位到两个原因：

1. `normalize_sku` 只删除首尾各一个字符，多空格或制表符会残留；
2. `Scheduler::inventory()` / `trace()` 只有声明没有定义。

本人要求只修第 1 个并加注释，AI 将 `src/app/cli.cpp:12-28` 改为用 `find_first_not_of` / `find_last_not_of` 去掉全部首尾空白、全空白返回空串、剩余字符转大写，并加 4 处中文注释。这是当时 AI 直接写入并进入提交的代码；提交前复核时又补了 `Scheduler::inventory()` / `trace()` 的两个访问器定义（见第 5 节）。

### 4.4 Q4 复核（`66d61cbf`）

本人第一次修改后，AI 用当前源码编译运行，得到 `S1 yes -1 yes 0`，指出问题仍在：判断条件写成 `item.second < 0`，只能发现库存已为负，发现不了“库存小于本单数量”；且未校验 `quantity <= 0`。改为 `item.second < quantity` 并补数量校验后，输出为 `S1 no 5 yes 0`，与题面一致。修改由本人完成，AI 只做复验。

### 4.5 Q2 / ROS 2（`451b45dd`）

确认 `ros2_ws/` 自初始提交起未被改动，Q2 的 simulator 与 dispatcher 是题目原有代码；并在干净目录中交叉验证 Q1、Q4、Q3 均通过，结论是当时只剩 Q5 文档；Q5 文档已在后续整理完成（见 4.7）。ROS 2 图后来已在 VirtualBox 的 Ubuntu + ROS 2 Jazzy 中实际跑通：`colcon build` 成功，`ros2 launch` 的六条输出与文档一致，两个节点自行退出。

### 4.6 环境与工具

AI 协助完成：AI 会话钩子的安装与排错、VS Code “Python 包装到全局”误报的确认（包实际只装在仓库 venv 中）、会话日志的读取与统计、以及按本人指令清理多余的会话目录。

### 4.7 Q5 文档整理（本次会话）

按题面第 5 节重写 `docs/README.md` 与 `docs/DESIGN.md`：前者补齐本地构建、Q4 调试、ROS 2 构建运行、六条输入/输出对照和三条故障排查；后者补齐命名空间职责、priority/stock 对比、状态转换表、Q4 复现与根因、修复前后记录和边界验证表。本地命令与输出按临时副本的构建结果核对；ROS 2 段最初按节点实现和题面事件整理，后已在 VirtualBox 的 Ubuntu + ROS 2 Jazzy 中实际跑通并核对六条输出。

## 5. 建议的处理

| 建议 | 处理 | 原因 |
|---|---|---|
| 安装 WSL 2 + Ubuntu 22.04 以运行 ROS 2 | 未采纳（改用 VirtualBox） | 本机无 WSL 发行版；已在 VirtualBox 的 Ubuntu + ROS 2 Jazzy 中实际运行，六条输出通过 |
| 提权运行 ACL 修复脚本以恢复 `build/` 写入 | 拒绝 | 不愿让 AI 修改系统权限；改用 `%TEMP%` 下的独立构建目录验证 |
| 清理 `workspace.json` 中失效的会话 ID | 未执行 | 超出“只做删除”的授权范围，未获同意 |
| 在 VS Code 弹窗中“创建虚拟环境” | 未采纳 | 会另建 `.venv`，与已有的 `.venv-agent-session-commit` 重复 |
| 删除 AI 遗留的 `_extract.py` | 已执行 | 该文件从未纳入提交，现已不在工作区 |

另外，本人最初对 Q4 的修法（只把扣减语句移到检查之后、仍用 `item.second < 0`）被 AI 指出仍然错误，已改为按数量比较；这属于经复核后采纳建议，不属“未采纳”。提交前复核时，本人也同意补上 `Scheduler::inventory()` / `trace()` 的两个只读访问器定义，以避免隐藏测试调用时链接失败；此前“3 不管”的答复相应改为采纳。

## 6. 结果如何验证

由于仓库内的 `build/` 目录存在 Windows 权限限制（写入 `CMakeCache.txt.tmp` 报 `Permission denied`），AI 的构建验证一律在 `%TEMP%` 下的独立副本中进行：复制当前源码 → `cmake -S . -B build -G "MinGW Makefiles"` → `cmake --build build` → `ctest`。

提交 `bddd1ec` 后在干净目录（`git archive bddd1ec` 导出）复验，结果：

| 检查 | 命令 | 结果 |
|---|---|---|
| 单元/集成测试 | `ctest --test-dir build --output-on-failure` | `100% tests passed, 2/2`（`public_tests`、`debug_task`） |
| 核心库演示 | `./build/core_demo` | 打印 `AIM OOP CW2 1.0`，退出码 0 |
| Q4 调试程序 | `./build/debug_task` | 输出 `S1 no 5 yes 0`，退出码 0，与题面目标一致 |
| 结构检查 | `python tools/validate_structure.py` | `Structure OK` |
| 输入规范化 | 自写探针 | 61 项检查、0 失败（含多空格、制表符、全空白、大小写） |
| 边界场景 | 自写探针 | 20 个场景全部通过（库存不足、恰好等于、忙碌站跳过、数量为 0/负、无空闲站、完成后库存不恢复） |

Q5 文档重写后，又在全新临时副本中按 `docs/README.md` 的本地命令逐条执行：配置与串行构建通过，`public_tests`、`core_demo`、`debug_task` 退出码均为 0，`ctest` 为 `2/2`；补拷 `ros2_ws` 后 `python tools/validate_structure.py` 输出 `Structure OK`。ROS 2 命令已在 VirtualBox 的 Ubuntu + ROS 2 Jazzy 中执行：`colcon build` 成功，六条输出与文档一致，两个节点自行退出。

构建时若使用 `--parallel 4`，本机的 `mingw32-make` 会报 `invalid output sync mutex`（环境问题，非代码问题）；改为串行 `--parallel 1` 即可通过。

## 7. 归档位置

AI 会话归档位于仓库内的 **`.agent-sessions/bundles/`**，随提交入库。当前唯一的归档包：

```
.agent-sessions/bundles/20261129T103910Z-7508-1795948750153441700.tar.gz
大小：1,380,557 字节
SHA-256：85441EE1D177BB4C4F2A2A26E791B82D2B18F5B489C59DFBEB8226EE525AEC15
```

文件名格式为 `<UTC 时间戳>-<进程号>-<纳秒>.tar.gz`，由提交时运行的钩子生成。该包内包含 5 条保留会话的原始记录与清单：

```
sessions/sessions/--D-cpp_opp_cw20904788--/session-17de0a5d-…/session.v4.jsonl.zstd.decompressed.jsonl
sessions/sessions/--D-cpp_opp_cw20904788--/session-451b45dd-…/session.v4.jsonl.zstd.decompressed.jsonl
sessions/sessions/--D-cpp_opp_cw20904788--/session-59bce21c-…/session.v4.jsonl.zstd.decompressed.jsonl
sessions/sessions/--D-cpp_opp_cw20904788--/session-66d61cbf-…/session.v4.jsonl.zstd.decompressed.jsonl
sessions/sessions/--D-cpp_opp_cw20904788--/session-d4efe9e8-…/session.v4.jsonl.zstd.decompressed.jsonl
manifest.json
```

`manifest.json` 记录了生成时间（`2026-11-29T10:39:10Z`）、代理名（`deepseek-harness`）、每个文件的完整大小与 SHA-256。

核对方式：

```bash
tar -tzf .agent-sessions/bundles/*.tar.gz        # 列出归档内的会话文件
git show --stat bddd1ec                          # 确认归档包随该提交入库
tar -xzOf .agent-sessions/bundles/*.tar.gz manifest.json   # 查看清单
```

归档的是**解压后的可读 JSONL**（每行一条消息/工具调用记录），不需要额外工具即可用文本编辑器查看。后续每次提交都会生成新的增量包并 `--amend` 进该提交；`.agent-sessions/source/` 在 `.gitignore` 中，`bundles/` 则被提交。

## 8. 记录完整性说明

本记录**不完整**，缺口如下，如实说明：

1. **5 条会话的日志已被删除**：`9da9b5c7`、`eeb06e66` 于 11-28 删除（前者为早期重复探索，后者为同一会话被复制出的 1 轮副本）；`e571ab6c`、`6e60fee5`、`f0b06fe0` 于 11-29 19:03 按本人指令删除（它们已被界面归档，但文件仍占位，导致钩子统计出 8 条）。删除前仅记录了它们的起止时间与轮数，正文不可恢复，也不在任何归档包中。因此 11-28 21:52 至 11-29 06:48 之间的约 58 轮交互没有第一手记录。
2. **归档包是 18:39 的快照**：之后的会话轮次（包括本次清理与本文档的撰写过程）尚未进入归档；下一次 `git commit` 会自动生成新包。
3. **AI 遗留文件的处理**：仓库根目录曾有一个未跟踪的 `_extract.py`（用途：用 pypdf 抽取 `Problem.pdf` 文本），它从未进入任何提交，现已不在工作区。
4. 其余 AI 产物均在系统临时目录（`%TEMP%`）中，未进入仓库。

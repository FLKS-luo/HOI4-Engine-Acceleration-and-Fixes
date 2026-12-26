# HOI4 引擎加速与综合修复
**HOI4 Engine Acceleration & Fixes · v1.0.2**　·　[English](#english)　·　[下载 / Releases](https://github.com/FLKS-luo/HOI4-Engine-Acceleration-and-Fixes/releases)

面向《钢铁雄心 IV》的独立引擎插件。重点减少开局加载、战时补给与寻路、每日结算和存档时的重复计算。原版可直接使用，不要求安装任何其他模组。

**适用范围：** Windows x64 · HOI4 1.20.2.1.0f3f（cd8b）· 本版以单人非铁人模式为测试范围。实际改善取决于处理器、战局和模组组合。

## v1.0.2 更新内容 · r207

- **各国补给交付**：将大型批次中发往同一目标的新记录一次合入，减少重复搬移。不改变补给量与定点精度。容量不足、键重复等情况交回原流程，表空间重叠则整批回退。首批和后续抽检由游戏实际执行；发现差异，本次进程停用该项加速。
- **陆路与铁路**：同一地点找到更低代价的路线后，跳过队列里已过时的候选项，减少重复搜索。
- **补给**：为一部分需要反复查询的国家记录建立索引，其他规模沿用原查找方式。
- **可选模组联动**：修正读档后调度状态的重建，并收紧前线补位检查。
- **诊断**：在每日计时表末尾追加分段耗时；原有列保持不变。

源码提交不会触发自动更新。只有正式版发布到 Releases 后，开启自动更新的安装才会收到推送。

## 安装

1. 正式版发布后，在 Releases 下载并完整解压 **HEAF-v1.0.2-Windows-x64.zip**。已从工坊下载？在 Paradox 启动器中找到组件，点击「在文件夹中显示」即可。
2. 保留文件夹，关闭游戏和启动器。
3. **只选一个**：双击 `自动安装.bat`，或双击 `自动安装并授权以后自动更新.bat`。
4. 核对游戏目录和冲突提示，输入 `YES` 确认安装。选择自动更新的玩家，再按提示输入 `AUTO` 授权。

**看到「安装成功」后，重新启动游戏即可。** 无需额外设置，也不用等待游戏内弹窗。

> 已装其他加速器？先运行 `检查冲突.bat`。本组件优先使用 `version.dll`。确认后会备份并替换或停用列出的冲突文件，HOI4-MT 等依赖原入口的插件可能失效。不想替换就取消。未识别的插件不会被删除，也不能保证兼容。

## v1.0.2 功能

| 场景 | 具体优化与修复 |
| --- | --- |
| 启动与模组加载 | 缓存文件路径和目录查询、减少重复查找缺失纹理，预读资源，按访问方式调整读取缓冲，复用着色器编译结果。 |
| CPU 调度 | 识别处理器拓扑和性能核、能效核，调整工作线程数量与分工；重任务优先分配，空闲线程分担剩余任务，减少忙等与重复唤醒。 |
| 补给网络 | 复用仍然有效的铁路和补给路径计算，优化最短路队列、补给评分、摩托化系数、部队补给查询与海区数据更新。 |
| 地图与寻路 | 优化地区和海军路径搜索，减少节点排序、重复查询与临时内存分配；合并部分重复的战区和控制区重建。 |
| 陆海空军与 AI | 加快部队属性、增援、编制评分、战线命令组、装备库存、海陆军周期更新、战略空军与机场计算。 |
| 国家与外交 | 优化资源、贸易、宗主关系、科研共享和外交目标筛选；在和会、内战及大批领土转移时合并重复结算。 |
| 事件与脚本 | 加速常见触发器、公式、修正值、变量、数组、国家标记和民族精神查询，减少多层脚本反复查表。 |
| 画面与界面 | 五速时分开安排画面刷新与模拟推进，后台降低刷新频率；优化可见性判断、绘制排序和界面元素清理。 |
| 内存与压缩 | 优化小块内存分配、容器清理、定点运算与压缩解压，减少多线程争用。 |
| 存档与传输 | 将部分存档写入移出主流程，退出时等待写入完成；优化联机传档的分块调度、确认和重传。未对所有联机组合做兼容性验证。 |
| 稳定性 | 防护部分界面空引用和缺失引用，切换对局时清理缓存；启动时检查引擎接口，跳过不匹配的优化。 |
| 安装与维护 | 自动识别工坊同库游戏目录，支持冲突检查、接管前备份、失败回退、手动更新、可选签名自动更新和卸载还原。 |

另针对作者的《黄粱一梦》及其衍生系列、《帝国雄心》等高负载 MOD 做了额外优化，以改善大型战局的运行流畅度。

## 更新与卸载

- **手动更新**：关闭游戏和启动器，双击 `更新.bat`。也可以下载新版完整包，解压后在新文件夹中运行它。
- **自动更新**：仅在输入 `AUTO` 后启用。当前 Windows 用户的计划任务每天检查一次 GitHub 最新正式版。如需查看结果，在资源管理器地址栏输入 %LOCALAPPDATA%\HOI4 Engine Accelerator\last-update.log。只替换通过签名清单校验的加载器和核心。游戏运行中、网络不可用或发现其他插件时会暂缓。不会代替你升级安装器。
- **取消自动更新**：运行 `取消自动更新.bat`，输入 `YES`。重新选择普通安装不会撤销已有授权。
- **卸载**：关闭游戏和启动器，先运行 `自动卸载.bat` 并确认，再取消工坊订阅。卸载会撤销授权并尝试恢复接管前的文件。若仍有其他插件，可能保留共享加载器。

## 遇到问题再看

- **找不到游戏**：选择包含 `hoi4.exe` 的文件夹，不是模组目录。提示版本不支持时，请等适配包。
- **下载了源码**：`Source code` 不是玩家安装包。请下载文件名以 `Windows-x64.zip` 结尾的压缩包。
- **自动更新没有运行**：确认已经授权，退出游戏和启动器后尝试手动更新。断网或签名验证失败时，原版本保留。
- **恢复失败**：保留游戏目录下的 `.hea-` 备份目录和 `.engine-accelerator.rc`，不要强行覆盖。反馈时请附游戏版本、插件版本和报错截图，隐去个人路径。

---

## English

**HOI4 Engine Acceleration & Fixes v1.0.2** is a standalone performance plugin for Hearts of Iron IV. It works with the base game and does not require another mod. The release targets Windows x64 and HOI4 1.20.2.1.0f3f (cd8b). Testing focuses on non-Ironman single-player games. Gains vary with hardware, campaigns and mods.

### Install

When a stable release is available, download the Windows package below. Pushing source code or saving a release draft does not trigger updates.

1. Download **HEAF-v1.0.2-Windows-x64.zip** from [Releases](https://github.com/FLKS-luo/HOI4-Engine-Acceleration-and-Fixes/releases) and extract the entire archive. For Workshop installs, select **Show in folder** in the Paradox Launcher.
2. Keep that folder open. Close the game and launcher.
3. Double-click **one** file: `自动安装.bat` for a standard install, or `自动安装并授权以后自动更新.bat` to opt into daily updates.
4. Check the game path and any conflict warnings. Enter `YES` to install. Enter `AUTO` at the separate prompt only if you want automatic updates.

**When you see 安装成功 (installation successful), restart the game.** No further setup or in-game confirmation is required.

Already using another accelerator? Run `检查冲突.bat` first. Confirming installation backs up and replaces the listed conflicting files. Other plugins that depend on the original `version.dll`, including HOI4-MT, may stop working. Cancel to keep them unchanged.

### Changes in v1.0.2 · r207

Large supply deliveries across countries are grouped by destination and merged once. Unsupported destinations use the original operation. Overlapping buffers cause the entire sweep to fall back. The game executes sampled sweeps; any mismatch disables this optimization for the process.

Land and rail searches skip superseded queue entries. Selected supply lookups use an index. Optional mod integrations rebuild scheduling state after loading a save and recheck reinforcements. The daily timing table retains its existing columns and adds a breakdown of tick time.

### Features

| Area | Changes |
| --- | --- |
| Loading | File and directory lookup caches, resource prefetch, adaptive buffering, missing-texture caching and shader reuse. |
| CPU scheduling | Topology-aware worker limits and core selection, heavy tasks first, work sharing, fewer redundant wake-ups and shorter waits. |
| Supply and paths | Reuse valid supply routes; streamline rail searches, motorization, supply scoring, naval and state pathfinding, queue operations and area rebuilds. |
| Forces and AI | Faster unit stats, reinforcement, division template scoring, frontline order groups, stockpiles, land and naval updates, strategic air and airbase calculations. |
| Countries and diplomacy | Faster trade, resources, subject relations, research sharing and diplomatic target selection. Batch redundant work during peace conferences, civil wars and territorial transfers. |
| Scripts | Faster common triggers, formulas, modifiers, variables, arrays, flags and national spirit lookups. |
| Rendering and UI | Separate speed-five simulation and frame pacing, lower background refresh, accelerate culling and draw sorting, and guard against invalid UI references. |
| Memory and saves | Reduce allocation contention, optimize containers, fixed-point calculations and compression, and queue save writes with an exit flush. |
| Transfers | Adjust multiplayer file-transfer scheduling, acknowledgements and retries. Multiplayer compatibility has not been established across all setups. |
| Stability | Clear session caches on game changes and skip incompatible optimizations when engine checks fail. |

Additional tuning targets demanding mods, including the author's Echoes of the Reich series and derivatives, as well as 帝国雄心.

### Updates and removal

- **Manual update:** Close the game and launcher. Run `更新.bat`. For an offline upgrade, run it from the newer extracted package.
- **Automatic updates:** After explicit authorization, a Windows task checks the latest stable GitHub release daily for the current user. It verifies a signed manifest before replacing the loader and core. A running game, network failure or other plugins can defer updates. Check %LOCALAPPDATA%\HOI4 Engine Accelerator\last-update.log for the last attempt. The installer itself is not replaced.
- **Stop updates:** Run `取消自动更新.bat` and confirm with `YES`. A standard reinstall does not cancel prior consent.
- **Uninstall:** Close the game and launcher. Run `自动卸载.bat` before unsubscribing. This revokes automatic updates and attempts to restore prior files. A shared loader may remain for other plugins.

If prompted for a folder, select the one containing `hoi4.exe`. If recovery fails, keep the `.hea-` backup folders and `.engine-accelerator.rc`. Report the game and plugin versions with a screenshot of the error, omitting personal information.

**来源与许可 / Credits and licensing:** [NOTICE.md](NOTICE.md) · [Source and build instructions](https://github.com/FLKS-luo/HOI4-Engine-Acceleration-and-Fixes/blob/main/BUILD.md)

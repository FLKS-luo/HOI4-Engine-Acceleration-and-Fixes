# HOI4 引擎加速与综合修复
**HOI4 Engine Acceleration & Fixes · v1.0.3 r215**　·　[English](#english)　·　[下载 / Releases](https://github.com/FLKS-luo/HOI4-Engine-Acceleration-and-Fixes/releases)

面向《钢铁雄心 IV》的独立引擎插件。重点减少开局加载、战时补给与寻路、每日结算和存档时的重复计算。原版可直接使用，不要求安装任何其他模组。

**适用范围：** Windows x64 · HOI4 1.20.2.1.0f3f（cd8b）· 本版以单人非铁人模式为测试范围。实际改善取决于处理器、战局和模组组合。

## HEAF v1.0.3 · r215

**战时流畅性、列车炮寻路与贸易地图修复** · 核心标识：`player-balanced-215`

- **战时补给**：在同一批大型补给任务内，空闲线程可提前准备后续查询。使用前按当前地图、通行权限和费用复核，数据有变化或结果未就绪时照常计算。
- **小时结算**：在符合条件的混合架构 CPU 上，让两次结算之间的部分命令计算临时使用性能核，进入下一次模拟前恢复原设置，减少战时长停顿。
- **首次进局**：首次恢复画面对象时也可临时使用性能核，完成后恢复。两项新调度只在已验证的游戏入口与处理器布局匹配时开启，不改变整局的核心分配。
- **列车炮**：修复分配给集团军后可能因寻路队列错误而停在原地的问题。
- **贸易地图**：资源列表为空、缺项或资源编号越界时，避免读取无效数据。

请完整解压新包，关闭游戏和启动器，按需选择一项：

- **首次安装**：运行新包的「自动安装.bat」。
- **已安装旧版，只想更新**：运行新包的「更新.bat」。如果旧版在线检查失败，不必先卸载。
- **要继续自动更新**：运行新包的「自动安装并授权以后自动更新.bat」，按提示输入 YES（若出现）和 AUTO。即使以前授权过，也请用新包重新授权一次，以替换旧的后台更新器。

### 延续自 r212 的优化

- **五速操作**：取消前台额外的 240 毫秒合帧等待。无法确认当前是五速时，不沿用上一次的高速状态跳过前台刷新。
- **战时补给**：减少重复查询和整理，独立的大批补给表可并行写入。复用查找位置时仍读取当前数值，校验异常会退出快速路径。
- **混合核调度**：符合条件时，让拖到最后的国家任务和高负载补给任务临时优先使用性能核，任务结束后恢复。
- **存档与读档**：减少连续存档时的缓冲区扩容，补上界面清理时对无效对象地址的保护。间歇性闪退仍在观察。

## 安装

1. 完整解压 Windows x64 玩家包。已从工坊下载？在 Paradox 启动器中找到组件，点击「在文件夹中显示」即可。
2. 保留文件夹，关闭游戏和启动器。
3. **只选一个**：双击 `自动安装.bat`，或双击 `自动安装并授权以后自动更新.bat`。
4. 安装器会查找 Steam 游戏库。找不到或有多份时，粘贴包含 hoi4.exe 的文件夹路径。核对游戏目录和冲突提示，输入 `YES` 确认安装。选择自动更新的玩家，再按提示输入 `AUTO` 授权。

**看到「安装成功」后，重新启动游戏即可。** 无需额外设置，也不用等待游戏内弹窗。

> 已装其他加速器？先运行 `检查冲突.bat`。本组件优先使用 `version.dll`。确认后会备份并替换或停用列出的冲突文件，HOI4-MT 等依赖原入口的插件可能失效。不想替换就取消。未识别的插件不会被删除，也不能保证兼容。

## v1.0.3 功能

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

**HOI4 Engine Acceleration & Fixes v1.0.3 r215** is a standalone performance plugin for Hearts of Iron IV. It works with the base game and does not require another mod. The release targets Windows x64 and HOI4 1.20.2.1.0f3f (cd8b). Testing focuses on non-Ironman single-player games. Gains vary with hardware, campaigns and mods.

### Install

Stable packages are available on [Releases](https://github.com/FLKS-luo/HOI4-Engine-Acceleration-and-Fixes/releases). Pushing source code or saving a release draft does not trigger updates.

1. Extract the entire Windows x64 package. For Workshop installs, select **Show in folder** in the Paradox Launcher.
2. Keep that folder open. Close the game and launcher.
3. Double-click **one** file: `自动安装.bat` for a standard install, or `自动安装并授权以后自动更新.bat` to opt into daily updates.
4. Check the game path and any conflict warnings. Enter `YES` to install. Enter `AUTO` at the separate prompt only if you want automatic updates.

**When you see 安装成功 (installation successful), restart the game.** No further setup or in-game confirmation is required.

Already using another accelerator? Run `检查冲突.bat` first. Confirming installation backs up and replaces the listed conflicting files. Other plugins that depend on the original `version.dll`, including HOI4-MT, may stop working. Cancel to keep them unchanged.

### Changes in v1.0.3 · r215

Core `player-balanced-215` adds five changes:

- A helper can prepare follow-up supply queries within a heavy batch. The requesting thread checks the current map, permissions and costs before using a result. Missing or stale results fall back to normal calculation.
- On supported hybrid CPUs, selected command processing between simulation ticks can temporarily use performance cores. The previous affinity is restored before the next simulation step.
- The first graphics device restoration can also use performance cores temporarily. Both new scheduling paths require a matching game build, entry points and CPU layout.
- Railway guns no longer get stuck because of a pathfinding queue error after army assignment.
- Trade map resource lookups guard against missing entries and out-of-range resource IDs.

Extract the new ZIP and close the game and launcher. For a fresh install run 自动安装.bat. To upgrade an existing installation run 更新.bat from the **new** folder. To replace an older scheduled updater, run 自动安装并授权以后自动更新.bat and confirm AUTO again.

Since r212, HEAF removes the extra foreground frame hold at speed five, optimizes supply lookups and large deliveries, and temporarily favors performance cores for eligible long-running tasks. It also improves buffer sizing for consecutive saves and guards against invalid GUI references during cleanup. Tested in single-player, non-Ironman games.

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

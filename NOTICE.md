# HEAF v1.0.3 · 来源与许可 / Credits and notices

2027-01-01 · FLKS-luo

r217：增加工坊自选的本地退出同步，保留手动安装。 / Optional local Workshop synchronization after exit; manual installation remains available.

r216：改用原生传档及本地联机保护，核对海军寻路缓存访问过的港口，增加离线检查与维护诊断。 / Native transfer, local multiplayer safeguards, naval path cache dependency checks and offline diagnostics.

r215：新增批内补给协作、结算间命令与首次画面恢复的临时调度。 / Adds checked in-batch supply preparation and scoped placement for command processing and initial graphics restoration.

r214（整合至 r215）：移植并扩展 nsYW/HOI4-Perf-Accelerator v1.2.4 的列车炮队列与贸易资源数组修复，保留原 SDK。 / Backports and extends the railway gun queue and trade resource fixes from nsYW/HOI4-Perf-Accelerator v1.2.4 (beb5713, 34662a6); SDKs unchanged.

r213：安装器显式声明 .NET Framework 4.8，修复部分环境中的在线更新连接。 / The installer targets .NET Framework 4.8 for HTTPS compatibility. Game binaries are unchanged from r212.

v1.0.3 (r212) 改进五速前台刷新、混合核调度、补给查找与并行写回、存档缓冲和界面清理防护，更新可选模组联动。 / This revision updates foreground rendering, hybrid scheduling, supply lookup and parallel delivery, save buffering, GUI cleanup and the optional mod adapter.

本项目基于 nsYW/HOI4-Perf-Accelerator v1.2.3 的源码和配套 SDK 独立构建，不是上游发行包。修改涉及玩家版标识、空军评分的数值截断顺序、小时循环、脚本查询、可选模组通信、陆军调度与战斗联动，并增加安装、还原和签名更新工具。

v1.0.3 (r210) 新增混合核小时调度、单命令路径复用、按策略校验的补给范围计算、补给队列与模板缓存、修正值边界检查。 / Adds hybrid CPU tick placement, single-order path reuse, policy-checked supply range planning, supply queue and template acceleration, and modifier bounds checks.

This is an independent build based on nsYW/HOI4-Perf-Accelerator v1.2.3 and its SDKs. Changes include version identification, rounding order in air scoring, hourly and script integration, optional mod support, land command and combat integration, installation, recovery and signed updates.

| 组件 / Component | 许可文本 / License in the source tree |
| --- | --- |
| Upstream project (MIT) | `src/general/LICENSE` |
| algo_core, sig_engine, engine_core, clausewitz_kit (GPLv3) | `src/general/sdk/<component>/LICENSE` |
| libdeflate | `src/general/src/third_party/libdeflate/COPYING` |
| mimalloc | `src/general/src/third_party/mimalloc/LICENSE` |
| zlib-ng | `src/general/src/third_party/zlib-ng/LICENSE.md` |

玩家包在 `licenses/` 下保留对应许可文本。集成核心包含 GPLv3 组件，不可只按上游 MIT 许可分发。对应版本的源码与构建步骤随发行提供，见源码包内的 `BUILD.md`。软件不提供担保。

The Windows package includes the original notices under `licenses/`. The integrated core includes GPLv3 components; the upstream MIT license alone does not cover the combination. See the matching release source archive and `BUILD.md` for rebuild instructions. This software comes without warranty.

# HEAF v1.0.2 · 来源与许可 / Credits and notices

2026-12-26 · FLKS-luo

本项目基于 nsYW/HOI4-Perf-Accelerator v1.2.3 的源码和配套 SDK 独立构建，不是上游发行包。修改涉及玩家版标识、空军评分的数值截断顺序、小时循环、脚本查询、可选模组通信、陆军调度与战斗联动，并增加安装、还原和签名更新工具。

v1.0.2 (r207) 新增按目标分组的全球补给交付合并及原生抽查，更新陆路与铁路寻路、补给查表、分段计时和可选联动的会话恢复。 / Changes in this revision: batched supply delivery with native sampling, land and rail search, supply lookup, tick timing and session recovery for optional integrations.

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

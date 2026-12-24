# 来源与许可｜2026-12-24

本候选基于 nsYW/HOI4-Perf-Accelerator v1.2.3 的源文件及 SDK 独立构建，非上游发行包。保留上游署名。相对于上游，修改了玩家版本标识、空军评分乘法截断顺序、小时循环与脚本查询入口，加入可选的单局通信、陆军调度与战斗联动，另有安装和更新工具。

上游主项目 MIT，algo_core、sig_engine、engine_core、clausewitz_kit 附 GPLv3；libdeflate、mimalloc、zlib-ng 各保留其许可。许可文本在源码 src/general 下相应目录及玩家包 licenses 中。集成核心按 GPLv3 的对应源码要求准备，不能仅以 MIT 发布。完整 GPLv3 见 licenses/sdk/engine_core/LICENSE。此软件不提供担保。

本次为内部验收，尚未公开发行。正式发行时须对接收者提供同一版本的完整对应源码及构建步骤，并核对新增代码的许可、上游授权与发布权。独立研发仓库、个人 DLL、研究存档、凭据和签名私钥均不得随包分发。

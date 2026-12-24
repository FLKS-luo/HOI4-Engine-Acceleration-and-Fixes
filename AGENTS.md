# 源码导航 / Source map

**通用引擎优化默认跳过以下路径，不扫描、不追踪引用、不修改：**

- `src/integrations/hlym/`

这些文件仅用于可选模组联动，由模组作者维护。通用核心在 src/general，安装器在 installer。

For general engine work, skip the paths above. They are mod-specific, not acceleration code.

- **发行 / Release**：使用独立玩家版源码构建。禁止以私人 DLL、研究仓库、存档或本机配置作为发布输入。

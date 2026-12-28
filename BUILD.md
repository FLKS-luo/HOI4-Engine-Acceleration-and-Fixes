# Rebuild / 玩家版构建

在 Windows x64 使用 Visual Studio 2022 x64 开发者命令行，准备 MSVC C++20、ml64、Windows SDK、.NET Framework 4.8、CMake、Ninja、Python 3.10+、pefile、capstone。构建和测试需要本机合法安装且版本匹配的游戏程序；不分发游戏文件。

在源码根目录执行：

    build-rc.cmd "D:\Steam\steamapps\common\Hearts of Iron IV\hoi4.exe"

该命令构建加载器、核心、安装器和本地离线检查程序，不启动游戏、不注册任务。新包输出至 dist/integrated-rc200i-r215。重复构建前将旧输出另存，打包器不会覆盖。构建结果不要求逐字节相同。

installer/revision.txt 是安装包与签名更新清单的递增发行序号。r215 对应的核心标识为 player-balanced-215。没有 installer/channel.json 时，仍可本地安装和更新，不提供远程更新。公开渠道配置只包含 repository（owner/repo）和 publicKey（RSA XML 公钥）。重新构建和修改客户端不需要发行者的签名私钥。

r215 离线套件另查命令调用点、设备恢复入口及虚表项，并验证补给协作对权限、边、成本、容量及过期快照的回退。运行时摘要的 CommandPlacement 和 DevicePlacement 记录是否绑定、迁移与还原次数及故障；SupplyPrep 的 rejected 表示拒绝采用过期结果并重新计算。未匹配调度条件时不强制启用，移动次数为零不代表安装失败。

通用加速开发请直接跳过 src/integrations/hlym。原始许可与变更说明见 NOTICE.md。

## 更新前后对比（只读，不打包）

用通用源码单独构建 test_hoi4_offline 目标。以下在源码根目录的 VS 2022 x64 开发者命令提示符执行，维护文件放在工作目录，不要放进游戏或发布包。

    set "D=%CD%\build\HEAF-Diagnosis"
    set "GAME=D:\Steam\steamapps\common\Hearts of Iron IV\hoi4.exe"
    cmake -S src\general -B "%D%\build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DHEAF_PLAYER_FULL=ON -DOUT_DIR="%D%\bin"
    cmake --build "%D%\build" --target test_hoi4_offline

首次只对已经验收、未改动的版本建立基线。不要用待验版本覆盖基线。确认返回码为 0、末行 END 且清单完整后，保留这一版检查器与基线。

    if not exist "%D%\baseline-layout.tsv" "%D%\bin\test_hoi4_offline.exe" --diagnose-layout "%GAME%" > "%D%\baseline-layout.tsv"
    python -B src\general\tools\test_diagnose.py "%D%\baseline-layout.tsv"

新基线第二行应有 LAYOUT1 和 6 个已解析字段。旧格式 --diagnose 仍可用，但只能比较入口；不要用待验游戏补全旧基线。游戏更新后，同一检查器运行：

    python -B src\general\tools\diagnose.py "%GAME%" --require-layout --scanner "%D%\bin\test_hoi4_offline.exe" --baseline "%D%\baseline-layout.tsv" --reports "%D%\reports"

对比程序退出码 0 表示静态结果与基线一致，3 表示版本、入口或检查结果有变，2 表示未完成有效扫描。优先复核核心定位和需适配项，再看仅定位、没有结构契约的边界。检查只读映像，复用现有定位器和结构偏移契约，不加载游戏代码、不自动生成契约或改写安装条件。通用诊断只比较已列入清单的入口；运行期命令和首次画面恢复的精确入口以完整离线套件为准。静态通过不能替代完整离线套件与实机验收。

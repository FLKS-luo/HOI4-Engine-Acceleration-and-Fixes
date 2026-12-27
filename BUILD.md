# Rebuild / 玩家版构建

在 Windows x64 使用 Visual Studio 2022 x64 开发者命令行，准备 MSVC C++20、ml64、Windows SDK、.NET Framework 4.8、CMake、Ninja、Python 3.10+、pefile、capstone。构建和测试需要本机合法安装且版本匹配的游戏程序；不分发游戏文件。

在源码根目录执行：

    build-rc.cmd "D:\Steam\steamapps\common\Hearts of Iron IV\hoi4.exe"

该命令构建加载器、核心、安装器和本地离线检查程序，不启动游戏、不注册任务。新包输出至 dist/integrated-rc200i-r213。重复构建前将旧输出另存，打包器不会覆盖。构建结果不要求逐字节相同。

installer/revision.txt 是安装包与签名更新清单的递增发行序号。r213 仅修复安装器，核心标识沿用 player-balanced-212。没有 installer/channel.json 时，仍可本地安装和更新，不提供远程更新。公开渠道配置只包含 repository（owner/repo）和 publicKey（RSA XML 公钥）。重新构建和修改客户端不需要发行者的签名私钥。

通用加速开发请直接跳过 src/integrations/hlym。原始许可与变更说明见 NOTICE.md。

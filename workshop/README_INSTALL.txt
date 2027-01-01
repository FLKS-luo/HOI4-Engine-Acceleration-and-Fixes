HOI4 引擎加速与综合修复 | HOI4 Engine Acceleration & Fixes
HEAF v1.0.3 r217 · 工坊离线版 / Offline edition · Windows x64 · HOI4 1.20.2.1.0f3f (cd8b)
工坊条目 3866234882。联机传档由游戏处理；同版双端进房和长期同步仍待实测。 / English below.

首次安装或更新
1. 保留本文件夹，关闭游戏和 Paradox 启动器。建议先备份重要存档。
2. 双击 HEAF.bat，选 1，核对游戏目录，输入 YES 确认。
   找不到游戏时，粘贴含 hoi4.exe 的文件夹路径，不是 exe 文件本身。
3. 看到成功提示后正常开游戏。不用在启动器的播放集中勾选。
   跑过游戏时间并正常退出后，可在游戏目录的 plugins\hoi4_perf_accel_summary.txt
   核对 HEAFCore: mode=player-balanced-217 和文件时间。

联机前
· 双方建议对齐游戏版本、校验码、模组顺序和实际加载的 HEAF 核心。只订阅不等于安装。
· 不用手动切换。人数未知或检测到多人时，新存档不走后台写入，保留正常的画面更新。
  同一世界见过多人后，暂时只剩一人也维持保护。仅有房主时，人数本身不能判定是否联机。
· 反馈时区分无法加入、无法开局、走时后不同步和速度问题。附双方本次的 HEAFCore、MPGuard、
  MPFeatures 和 MpTransfer 四行，隐去个人路径。无法进入游戏时看插件日志 [MPBuild]。

旧版用户
· 若曾授权自动更新，请先用原包「取消自动更新.bat」撤销，再装本版。
  原包丢失时，可从对应公开版本找回；不要用「再次安装」代替撤销。
· 普通 r215 或 r213 可直接选 1 更新。若提示原安装接管过其他插件，请先在原包卸载以恢复旧备份。
  检测到其他加载器、插件 DLL、文件被改动或更新的版本时会停止。不要强行覆盖。
· 不与 HOI4-MT、其他原生加速器或同名加载器叠装。检查冲突选 2，不写入游戏目录。

以后怎么更新、如何卸载？
· Steam 默认只更新工坊目录。想立即更新（尤其联机前），关闭游戏和启动器，运行新版菜单选 1。
· 可选：先用 1 安装本版，再打开菜单，选 4 并输入 YES，授权使用本地助手 HEAF.ExitSync.exe。
  需要 .NET Framework 4.8。选 5 撤销并取消等待中的同步；选 2 查看状态及上次结果。
· 启动时首次画面回调会检查工坊版本。没有新版就退出；若有签名有效的新版，本局仍用旧版。
  退出游戏并关闭启动器后，助手再次核对签名、游戏版本及安装文件，备份后更新。下次启动生效。
  游戏中途下载的更新等下次启动再检查。请等同步结束再重新启动。启动器超过两分钟未关闭则暂缓。
· 若插件未加载、启动过早崩溃、助手或游戏版本变化，自动同步可能无法运行。用新版菜单选 2，
  确认兼容后选 1，再选 4。授权记录和结果在游戏目录 HEAF.ExitSync 下的 consent.txt 和 status.txt。
· 先运行 HEAF.bat → 3 并确认卸载，再取消订阅。只取消订阅不会删除已安装的文件。
· 此菜单使用 Windows 自带 PowerShell 只读检查游戏、文件与冲突；文件复制由批处理完成。
  它不联网下载，不注册服务，不创建计划任务，不要求修改系统安全设置。
· 成功安装后，游戏目录应有 version.dll、plugins\hoi4_perf_accel.dll 和 .engine-accelerator.rc。
  更新或卸载会将原文件保存至游戏目录下的 .heaf-backup-…，不会改写存档。
  如中断，请勿启动游戏或删除 .heaf-offline-txn、.hea-…、.heaf-backup-… 和安装记录。
  先保留提示、版本和目录信息，隐去个人路径后反馈。

手动安装（仅限已确认版本匹配、无旧安装和其他原生插件的干净目录）
关闭游戏和启动器。只从 HEAF 子目录按以下位置复制两个文件，不要复制整个工坊目录：
  HEAF\version.dll                  → 游戏目录\version.dll
  HEAF\plugins\hoi4_perf_accel.dll  → 游戏目录\plugins\hoi4_perf_accel.dll
没有 plugins 文件夹可新建。若已有同名文件、其他插件、旧安装记录或游戏版本不符，请停下。
手动安装不产生安装记录；文件仍与本版一致时可用本包菜单 3 移出。手动还原时仅移出自己复制
且没有被更换的两个文件，不要删除整个 plugins 文件夹。禁止用手动复制绕过版本或冲突提示。

Windows x64 · Install, update and remove
· Close HOI4 and the Paradox Launcher. Back up important saves. Run HEAF.bat.
  1 = install or update, 2 = check only, 3 = uninstall, 4 = enable exit sync, 5 = disable, 0 = exit.
  Confirm the folder containing hoi4.exe and type YES. No playset entry is required.
· A standard r215 or r213 installation can update directly. If you opted into earlier automatic updates,
  disable them first with 取消自动更新.bat from the previous package. For an installation that took
  over a third-party plugin, use the previous uninstaller first to restore its backups.
· Do not combine with another native accelerator. Never overwrite a conflict or unsupported build.
  This package uses Windows PowerShell only for local checks. No downloads or scheduled tasks.
· Steam updates the Workshop folder only. For an immediate update, especially before multiplayer,
  close the game and launcher and choose 1. After installing, run the menu again and confirm 4
  with YES to opt into HEAF.ExitSync.exe (.NET Framework 4.8). Choose 5 to cancel pending sync.
· The local helper checks at the first display callback. If no update is available, it exits.
  For a newer signed build it waits until the game and launcher close, rechecks the signature,
  game build and installation, then backs up and updates the files for the NEXT launch.
  A download during play is detected on a later launch. Wait for sync to finish before restarting.
  If the launcher stays open for over two minutes, the update is deferred.
· Early crashes, an inactive plugin or a changed helper or game build may prevent automatic updates.
  Check option 2, then use 1 and 4 again if compatible. Consent and results are in the game's
  HEAF.ExitSync folder (consent.txt and status.txt). No network access, services or scheduled tasks.
  Remove with option 3 BEFORE unsubscribing. Previous files move to .heaf-backup-... in the game
  folder. If interrupted, keep all backup, transaction and state files and seek assistance.
· Manual install is for a clean, matching game with no other native plugin. Copy HEAF\version.dll
  next to hoi4.exe and HEAF\plugins\hoi4_perf_accel.dll to the game's plugins folder. Do not replace
  existing files. Only remove your own unchanged copies. Option 3 recognizes the exact manual pair.
· After time has advanced and you quit normally, look for HEAFCore: mode=player-balanced-217
  in the current plugins\hoi4_perf_accel_summary.txt. Multiplayer testing on two PCs is pending.
· Align game version, checksum, mod order and loaded HEAF revision. The game handles file transfers.
  With unknown or multiple players, new saves bypass background writes and visual skips are off.
  A solo host may look like single player until another participant is observed.
· Report the stage (join, start, time progression, desync or slowdown) and HEAFCore, MPGuard,
  MPFeatures and MpTransfer from both summaries. If joining fails, check [MPBuild] in the log.

源码、致谢和许可 / Sources, credits and licenses: NOTICE.md, licenses/

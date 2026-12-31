# Gardener 更新发布

在持有发布密钥的 Windows 用户账户下运行。项目用当前账户的 Windows CNG 密钥 `GardenerPixel.Release.v1` 签发清单。只有公钥放在 `src/garden/update_key.h`。不要删除密钥、重置该 Windows 用户或用新密钥直接替换现有公钥。需要迁移签名身份时，先用旧密钥发布包含新公钥的过渡版本。更新签名与 Windows Authenticode 代码签名用途不同。

## 发布新版本

1. 安装项目所需的 VS C++ x64 工具和 Windows SDK。首次用 GitHub CLI 发布前执行 `gh auth login`，确认账号对 `nihaoadj/pet` 有发布权限。
2. 在仓库根目录执行下例。版本号须大于已有版本，每段最多四位。每条说明最多 17 个 UTF-16 代码单元，最多两条。第一条会显示在提醒气泡中，两条都会写入版本头，供「本次更新」卡片离线显示。普通优化用 `general`，新增皮肤选 `skin`，新增动作选 `action`，这也决定园丁提醒的内容。

```powershell
.\scripts\release.ps1 -Version 1.2.3 -Feature general -Notes '优化园丁的互动反馈','改善更新体验' -Publish
```

省略 `-Publish` 只在本地构建并签名。脚本更新版本头、执行 `garden stage`、运行测试并由客户端验证签名。已在本机验证过相同版本的 `build\Gardener.exe` 和 `build\garden_update_tests.exe` 时可加 `-UseBuilt` 跳过重新构建。产物在 `build\releases\v版本号\`。脚本负责发布程序和签名清单。源码需要单独提交并推送。希望 Release 的源码标签与程序一致时，先把对应源码提交并推送。

只发布一套 Gardener。主程序为 `Gardener.exe`，旧版 v1.2.0 和 v1.2.1 的更新器固定请求 `GardenerPixel.exe`。发布时为同一程序保留兼容下载地址，两个下载文件的 SHA-256 必须与 `gardener.update` 记录的一致。更新时沿用当前程序路径和原来的存档目录。

每个正式版本使用独立标签和不可复用的版本号。发布后运行 `.\build\garden_update_tests.exe --live`，用与客户端相同的 WinHTTP、CNG 逻辑检查公开下载。该命令会下载到临时目录、校验并清理，不会启动下载的文件。

## 选择首次见面的展示内容

每次发布指定一个重点。下列示例只在本地打包，实际使用时将版本号、说明和展示目标换为本次更新的内容。皮肤和动作版本必须指定 `-Showcase`。普通版本省略这个参数。

```powershell
.\scripts\release.ps1 -Version 1.3.0 -Feature skin -Showcase Nymph -Notes '宁芙园丁来打招呼啦'
.\scripts\release.ps1 -Version 1.3.1 -Feature action -Showcase Gift -Notes '展示献花动作'
.\scripts\release.ps1 -Version 1.3.2 -Feature action -Showcase NymphSwing -Notes '演示宁芙的花藤秋千'
```

名称区分大小写。可选项见 [showcase.h](../src/garden/showcase.h) 的 `resolve`。新皮肤或动作首次接入时，在对应清单增加一项，专属动作需要同时指定所属装扮。只允许可单独播放的动作。发布参数会写入版本头和程序的文件属性，编译时校验名称。签名清单仍使用原来的类型字段，旧版可以正常下载新版。复用编译产物时，程序、更新说明、展示对象和验证工具应来自同一次构建。

## 验证与恢复

- 在配置了 x64 编译器的 PowerShell 中运行 `.\tests\garden_upgrade.ps1`，使用临时签名密钥和独立进程测试成功替换与启动失败回滚。该测试不访问用户存档。
- 构建像素版后，运行 `.\tests\garden_upgrade.ps1 -Desktop` 可追加完整升级演练。使用本地签名测试包和独立桌面，验证更新后宁芙访客自动出现、第二次启动不重复、常驻窗口数和好感度保持不变。
- 运行 `.\build\garden_desktop_tests.exe 1 showcase`，在独立测试桌面验证访客出场、自动离场、动作重播、长动作以及原角色位置与装扮。
- 运行 `.\build\garden_desktop_tests.exe 2 updates` 验证专注时静默、提醒自动消失、彩蛋换装。运行 `.\build\garden_desktop_tests.exe 2 idle` 采样双园丁待机表现。
- `gardener.update` 由 UTF-8 版本清单和尾部 64 字节 ECDSA P-256 签名组成。程序只从指定仓库的对应版本地址下载 EXE。CNG 检查签名，通过后再比较版本号、文件大小及 SHA-256，安装前复核。
- 需要手动恢复时，先退出全部园丁并复制整个数据目录。若 `updates` 中保留了 `previous.exe` 和 `previous.dat`，可用它们恢复原程序及当时的 `companion.dat`。恢复旧数据前务必核对备份时间，避免丢失后续进度。

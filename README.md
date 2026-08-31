# 修复 Windows 11 2026-08 补丁版自定义光标主题失效的bug
# Fix for the bug where custom cursor themes fail in Windows 11 (August 2026 patch builds)

在更新 Win 11 26x00.9278（基底版本26100.1）或者是26220.9223（基底版本26100.6）后发现，无论怎么设置光标，屏幕中始终显示“Windows 经典光标”。
本项目提供一个无需管理员权限的临时修复：读取当前用户鼠标方案的注册表配置设置，通过 Windows 官方 `SetSystemCursor` API 将它们重新应用到当前登录会话。

After updating to Windows 11 build 26x00.9278 (base version 26100.1) or 26220.9223 (base version 26100.6), it was observed that the "Windows Classic" cursor is always displayed on screen, regardless of cursor settings.
This project provides a temporary fix that does not require administrator privileges: it reads the current user's mouse scheme configuration from the registry and re-applies them to the current login session using the official Windows `SetSystemCursor` API.

## 已知平台环境

- Windows 11 25H2 26100.9278
- Windows 11 Beta 26220.9223
- 第三方 `.cur` 光标方案，光标设置

其他 Windows 11 构建也可能出现相同现象，但尚未验证。已知rs_prerelease和rs_flight尚未出现这个bug，Experimental也没有这个bug（虽然与26220一样，同属于26100.6的基底版本）
Windows PE 环境（26100.9278，26100.9223）未知

## Known Platform Environments

- Windows 11 25H2 26100.9278
- Windows 11 Beta 26220.9223
- Third-party `.cur` cursor schemes and settings

The same issue may occur in other Windows 11 builds, though this has not yet been verified. This bug is not present in `rs_prerelease` or `rs_flight` branches, nor in the `Experimental` channel (even though the latter shares the same 26100.6 base version as 26220).
Status in Windows PE environments (26100.9278, 26100.9223) is unknown.

## 现象表述

- `main.cpl` 控制面板项目的“指针”页面可以看到方案设置。
- `HKEY_CURRENT_USER\Control Panel\Cursors` 中的各个项目存在
- 光标文件存在，并且可以通过 `LoadCursorFromFileW` 正常加载。
- 点击“应用”、重启应用，甚至注销后重新登录，Arrow/Hand 等光标仍可能显示为 Windows 经典样式。
- 其他光标状态可能正常，或因为外观接近而不容易发现异常。

## Symptom Description

- Scheme settings are visible on the "Pointers" tab of the `main.cpl` Control Panel applet.
- Registry entries under `HKEY_CURRENT_USER\Control Panel\Cursors` exist.
- Cursor files exist and can be loaded correctly via `LoadCursorFromFileW`.
- Even after clicking "Apply," restarting applications, or signing out and signing back in, cursors such as Arrow and Hand may still appear in the Windows Classic style.
- Other cursor states may appear normal, or anomalies may be difficult to detect due to visual similarities.

## 已知测试现象

已确认的事实：

1. 光标包安装成功，文件和注册表路径均正确。
2. Windows 当前会话中的 `OCR_NORMAL` 和 `OCR_HAND` 系统光标内容仍是经典样式，与注册表指定文件不一致。
3. 直接调用 `SetSystemCursor` 后，系统光标与注册表指定文件的像素内容完全一致，屏幕显示立即恢复正常。

因此，问题发生在“注册表方案 -> 当前登录会话的系统光标槽位”这一装载环节，而不是光标文件损坏或安装路径错误。

目前没有证据表明微软已公开确认该问题。它可能与 Insider 构建中的光标初始化、辅助功能指针设置或传统控制面板方案兼容性回归有关，具体内部原因仍待确认。
## Known Test Observations

Confirmed facts:

1. Cursor packs install successfully; both file and registry paths are correct.
2. The `OCR_NORMAL` and `OCR_HAND` system cursors in the current Windows session remain in the Classic style, inconsistent with the files specified in the registry. 3. After directly calling `SetSystemCursor`, the system cursor matches the pixel content of the file specified in the registry exactly, and the screen display immediately returns to normal.

Therefore, the issue lies in the loading process—specifically between the "registry scheme" and the "system cursor slot for the current login session"—rather than being caused by a corrupted cursor file or an incorrect installation path.

There is currently no evidence that Microsoft has publicly acknowledged this issue. It may be related to cursor initialization in Insider builds, accessibility pointer settings, or a regression in compatibility with legacy Control Panel schemes; the specific internal cause remains to be confirmed.


## exe使用方法

### 直接使用即可

1. 先通过 Windows 设置或 `main.cpl` 选择所需的自定义光标方案。
2. 双击 `fix_cursor_bug_on_11.exe`。
3. 所有鼠标设置应该会立即变为当前方案中的样式，且一些光标未声明，会自动跳过，不会中断。

程序在管理员和非管理员下均可运行，可以提权，也可以不提权。

## Execution Usage

### Direct Usage

1. First, select your desired custom cursor scheme via Windows Settings or `main.cpl`.
2. Double-click `fix_cursor_bug_on_11.exe`.
3. All mouse settings should immediately switch to the style defined in the current scheme; any undefined cursors will be automatically skipped without interrupting the process.

The program runs with or without administrator privileges; elevation is optional.

## 自动运行

该修复作用于当前登录会话，注销、系统更新或某些设置变更后可能需要再次执行。

需要登录时自动应用：

1. 按 `Win + R`。
2. 输入 `shell:startup` 并回车。
3. 在打开的启动文件夹中复制 `fix_cursor_bug_on_11.exe` 的exe文件。
4. （可选）添加系统启动项：HKLM\software\Microsoft\Windows\CurrentVersion\Run 创建“字符串值”，路径指向这个exe文件

## Automatic Execution

This fix applies to the current login session; you may need to run it again after logging out, performing a system update, or changing certain settings.

To apply automatically upon login:

1. Press `Win + R`.
2. Type `shell:startup` and press Enter.
3. Copy `fix_cursor_bug_on_11.exe` into the Startup folder that opens.
4. (Optional) Add a system startup item: Create a "String Value" under `HKLM\software\Microsoft\Windows\CurrentVersion\Run` pointing to the path of this EXE file.

## 程序行为

程序只执行以下操作：

1. 读取 `HKEY_CURRENT_USER\Control Panel\Cursors` 中的所有光标项目。
2. 展开路径里的 `%SYSTEMROOT%` 等环境变量。
3. 检查各个光标项目 `.cur` 或 `.ani` 文件是否存在，若不存在，则不应用。
4. 使用 `LoadCursorFromFileW` 加载光标。
5. 使用 `SetSystemCursor` 替换当前会话中的 `OCR_NORMAL` 等一些光标声明。

该exe程序不会修改注册表，不会下载文件，也不需要管理员权限。

## Execution Behavior

The execution file performs only the following actions:

1. Reads all cursor entries from `HKEY_CURRENT_USER\Control Panel\Cursors`.
2. Expands environment variables (such as `%SYSTEMROOT%`) within the paths.
3. Checks if the `.cur` or `.ani` file for each cursor entry exists; if not, it skips that entry.
4. Loads the cursor using `LoadCursorFromFileW`.
5. Replaces specific cursor definitions (such as `OCR_NORMAL`) for the current session using `SetSystemCursor`.

The execution file does not modify the registry, download files, or require administrator privileges. ## Restoration Methods

## 恢复方法

可以使用任意一种方式恢复：

- 打开 `main.cpl`，重新选择并应用 Windows 默认方案。
- 注销当前账户后重新登录。
- 选择其他光标方案后再次运行exe程序。

## Restoration Ways
You can restore the settings using any of the following methods:

- Open `main.cpl`, then re-select and apply the default Windows cursor scheme.
- Log out of the current account and log back in.
- Select a different cursor scheme and then run the executable again.

## 已知限制

- 修复不是永久修改；Windows 重新初始化系统光标后可能失效。

## Known Limitations

- The fix is ​​not permanent; the changes may be lost if Windows re-initializes the system cursors.

## 参考资料
## References

- [SetSystemCursor function](https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-setsystemcursor)
- [LoadCursorFromFileW function](https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-loadcursorfromfilew)
- [SystemParametersInfoW function](https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-systemparametersinfow)

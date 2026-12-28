# AGENTS.md

本文件规定在本仓库（`BrowSwitch` / 浏览器快切）中进行开发、构建、提交与发布时必须遵守的工程约束。

---

## 核心铁律（每轮必须执行）

1. **每轮编译必须同步更新 `dist/`**
   - 凡是修改了源码、资源文件（`.qrc` / 图标）或翻译文件（`.ts` / `.qm`）并执行编译后，**不能只停留在 `build-debug/` 或 `build-release/`**，必须执行部署脚本将最新 Release 产物更新至 `dist/`：
     ```powershell
     .\scripts\deploy.ps1 -QtRoot "D:\RUANJIAN\QT6\6.8.3\mingw_64" -MingwBin "D:\RUANJIAN\QT6\Tools\mingw1310_64\bin"
     ```
   - 执行 `deploy.ps1` 前须检查 `dist/` 内是否混有用户的个人运行时文件（如 `shortcuts/`、`profiles/`、`browswitch.config.json`、`browswitch.state.json` 及旧版 `browser-switcher.config.json`、`chrome-default.state.json`），避免误删个人数据。
   - 更新 `dist/` 后，必须对 `dist\BrowSwitch.exe` 执行离屏冒烟验证（`dist\platforms\` 仅打包 `qwindows.dll`，离屏模式须指向 Qt SDK 插件目录以加载 `qoffscreen.dll`）：
     ```powershell
     $env:QT_QPA_PLATFORM = 'offscreen'
     $env:QT_PLUGIN_PATH = 'D:\RUANJIAN\QT6\6.8.3\mingw_64\plugins'
     (Start-Process -FilePath .\dist\BrowSwitch.exe -ArgumentList '--smoke' -Wait -PassThru).ExitCode
     ```

2. **每轮更改必须提交仓库**
   - 每轮改动在完成测试、`dist/` 更新和验证后，**必须将本次有效更改提交到 Git 仓库**（`git add` + `git commit`，并同步推送至远端分支 `origin/main`）。
   - 提交前必须检查 `git status` 与 `git diff --stat`，严禁将个人运行时数据、临时脚本或构建目录提交进仓库（`.gitignore` 已忽略 `build-debug/`、`build-release/`、`dist/`、`release-artifacts/`、`shortcuts/`、`profiles/`、`browswitch.config.json`、`browswitch.state.json`、`browser-switcher.config.json`、`chrome-default.state.json`）。
   - 提交信息应清晰概括本次功能/修复范围，避免模糊无意义的 commit message。

3. **仅在用户明确允许时才可上传新的 Release**
   - **未经用户明确许可，严禁执行任何 Release 发布动作**，包括但不限于：
     - 创建或推送版本标签（如 `git tag v*`、`git push origin v*`）；
     - 调用 `gh release create`、`gh release upload` 或任何 GitHub API 上传新的 Release / 附件；
     - 擅自修改版本号并对外发布便携压缩包。
   - 仅当用户明确指示“上传/发布新 release”时，才可使用 `.\scripts\deploy.ps1 -Version <版本号> -CreateZip` 生成便携包与 `SHA256SUMS.txt` 并执行发布流程。

---

## 开发与构建规范

### 工具链（本机固定路径）
- **Qt 6.8.3 (MinGW 64-bit)**：`D:\RUANJIAN\QT6\6.8.3\mingw_64`
- **MinGW GCC 13.1.0**：`D:\RUANJIAN\QT6\Tools\mingw1310_64\bin`
- 禁止混用 MSVC (`msvc2022_64`) 或 `llvm-mingw_64` 套件，ABI 不通用。
- PowerShell 每次命令为独立会话，手动执行 `qmake` / `mingw32-make` / `tst_core.exe` 前须前置 PATH：
  ```powershell
  $env:PATH = "D:\RUANJIAN\QT6\Tools\mingw1310_64\bin;D:\RUANJIAN\QT6\6.8.3\mingw_64\bin;" + $env:PATH
  ```

### 目录结构
- `src/core/`：无 UI 核心静态库（浏览器探测、命令构建、快捷方式读写、HKCU 注册表安全重定向与回滚、状态/配置存储与内置目录管理）。
- `src/app/`：Qt Widgets 桌面应用（主窗口、分组/快捷方式编辑器、样式表、图标与多语言资源）。
- `tests/`：基于 QtTest 的核心单元测试（`tst_core.cpp`）。
- `translations/`：6 份非英文翻译源文件（`app_zh_CN.ts`、`app_zh_TW.ts`、`app_ar.ts`、`app_fr.ts`、`app_ru.ts`、`app_es.ts`）及其编译产物 `.qm`。
- `scripts/`：翻译编译脚本（`build_translations.ps1`）与 Release 部署打包脚本（`deploy.ps1`）。

### 多语言约束
- 项目支持 7 种界面语言（英文源码 + 上述 6 种 `.ts`/`.qm`，含阿拉伯语 RTL 镜像）。
- 凡新增或修改 `tr(...)` 或 `QCoreApplication::translate(...)` 文案，**必须同步更新全部 6 份 `.ts` 文件**，并运行 `.\scripts\build_translations.ps1` 重新生成 `.qm`（要求全部条目 finished，0 unfinished）。

### 每轮标准交付检查清单
1. 如涉及文案变更：运行 `scripts/build_translations.ps1` 编译全部 6 份 `.qm`。
2. 编译并运行单元测试：`tst_core.exe` 全部用例 `PASS`（0 failed），编译期 `-Wall -Wextra` 零警告。
3. 运行 `scripts/deploy.ps1` 同步更新 `dist/`，并通过 `dist\BrowSwitch.exe --smoke` 冒烟验证。
4. 检查 `git status`，按规范提交并推送仓库；**不创建标签、不上传 Release**（除非本轮获得用户明确许可）。

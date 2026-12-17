# 小米平板 6 Pro（liuqin）Linux 移植 —— 交接文档

> 更新时间：2026-12-17 · 用于新会话继续工作
> 设备：Xiaomi Pad 6 Pro（liuqin，SM8475，Adreno 730），bootloader 已解锁

---

## 1. 三条线，别搞混

| 项目 | 仓库 | 状态 |
| --- | --- | --- |
| Zaviya（SteamOS/Arch） | zhao20100913/Xiaomi-Pad-6-Pro-steamos | 已发布 v0.7.8 / v0.7.9（Wi-Fi 版） |
| FydeOS/ChromaOS 移植 | 同上 | 镜像 v0.7.1 / v0.7.2 / v0.7.3 已出，**未上机** |
| 主线内核（**当前主线任务**） | zhao20100913/liuqin-linux | **全量移植 v0.3 编过并发布 Release**；下一步只有真机验证 |

**当前状态**：`wkai343/liuqin-linux-kit` 的 100 个补丁已三方合并进主线 **v7.4-rc6**，
`Image`、`sm8475-xiaomi-liuqin.dtb`、`modules.tar.zst` 编译通过并发布
`v0.3-mainline-v7.4-rc6`。

**唯一未完成项**：**未在真机启动/验证**。不要再把时间花在「能不能编过」上，
下一步必须是真机启动、抓日志、逐项验证外设。

---

## 2. 工作环境与 token（新会话先看这里）

- 工作目录 `/root/workspace`：
  - `sk/` = `Xiaomi-Pad-6-Pro-steamos` 的工作副本（Zaviya + ChromaOS，含 `scripts/`、`chromaos/`、`.github/workflows/`）
  - `lk/` = `liuqin-linux-kit` 的 clone（补丁在 `build/kernel/patches/linux-7.3/`，配置在 `build/kernel/configs/`，source.json 里有 100 个补丁列表）
  - `liuqin-linux/` = 主线内核仓库工作副本（已配可写 remote）
- Token：
  - `/root/.liuqin-token` → 可写 `liuqin-linux`（且可触发 workflow_dispatch / releases）
  - `git config remote.origin.url`（在 sk 里）里嵌着可写 steamos 仓库的 `x-access-token:github_pat_…`
  - `/root/workspace/.gh/env` 的 `GH_TOKEN` = 只读
  - `/root/.sp-token` = 旧 dispatch token（**现在 dispatch 用 /root/.liuqin-token 才成功**）
- 网络：GitHub 经常超时/TLS 中断，**重试 / 用 Contents API**；kernel.org 能过

---

## 3. liuqin-linux 现状（重点）

### 3.1 正式全量路线：`build-full.yml`
Release **`v0.3-mainline-v7.4-rc6`**（2026-12-18 已核对发布资产）：`Image`（63,937,024 B）、
`sm8475-xiaomi-liuqin.dtb`（134,067 B）、`modules.tar.zst`（6,285,038 B）、`kernel.release`
（`7.4.0-rc6-liuqin-fedora-v73-dirty`）、`SHA256SUMS.txt`、`README.md`。

工作流：`.github/workflows/build-full.yml`（手动 dispatch；`release_tag` 留空只编不发）：

1. clone 主线 `kernel_tag`（默认 v7.4-rc6）+ 7.3.6，按 `kit_ref` 取 kit（固定 commit）；
2. 把 kit 100 个补丁套到 7.3.6；
3. 以 v7.3.6 为基线，把 kit 树 274 个改动文件逐文件 `git merge-file` 到 7.4
   （166 自动合并 / 54 新文件 / 26 冲突 / 1 跳过）；冲突保留 7.4 文件，
   再尝试严格套 kit diff（无 fuzz）；
4. 显示栈文件恢复 7.4 后套 `patches/display.patch`；
5. DP 的 `dp_display.c` / `dp_panel.c` 恢复 7.4；
6. 套 `patches/port-7.4-api.patch`（手工 API 适配，见 3.3）；
7. `make Image dtbs modules` → 打包 → 传 artifact，填了 `release_tag` 就发布 Release。

### 3.2 旧增量路线：`build.yml`
只把 `scripts/apply-liuqin-drivers.sh` 白名单里的 liuqin 驱动覆盖到主线，
并套 `display.patch` + `qcom-scm-qseecom.patch`；最后一个版本是
`v0.2-mainline-v7.4-rc6`。保留作备用/对比，不要再用它当主交付。

### 3.3 `patches/port-7.4-api.patch`（修掉的 42 个编译错误 + 6 个 modpost 错误）

7.4 相比 kit 的 7.3.6 有这些漂移，已逐条手工合并：

| 位置 | 内容 |
| --- | --- |
| `include/drm/drm_panel.h` + `drivers/gpu/drm/drm_panel.c` | `drm_panel_funcs.{prepare,apply}_live_refresh`、`recover_touch`、`finish_touch_recovery`；panel bridge 的 live-refresh 与首帧 cookie 包装 |
| `include/drm/drm_mipi_dsi.h` | `mipi_dsi_host_ops.get_refresh_rate`、`MIPI_DSI_MODE_LIVE_VFP` |
| `drivers/gpu/drm/msm/dsi/{dsi_host,dsi_manager,dsi}.*` | 0024 的 live VFP/HFP 时序切换与命令 DMA 调度（DPU 侧已经调用，vmlinux 链接时必须补回） |
| `include/linux/pwrseq/provider.h` + `core.c` | `pwrseq_target_data.set_retention`、`pwrseq_set_retention()` |
| `drivers/media/platform/qcom/iris/*` | SM8450 平台数据（`.firmware_desc_gen2` / 7.4 字段）、`resume_without_payload`、`enc_dpb_per_buffer`、`requires_secure_arp`、`enc_drain_no_success` |
| `drivers/media/i2c/imx596.c` | v4l2 subdev `set_fmt` / `get_selection` 增加 `client_info` 参数 |
| `drivers/gpu/drm/msm/dp/*` | 恢复 7.4 `dp_display.h` / `dp_panel.h`（`msm_dp_panel_get` 签名、`audio_enabled`）；在 7.4 DP 上补回 kit 的首帧音频链路 `msm_dp_audio_complete_frame()` 等 |
| `drivers/remoteproc/qcom_q6v5_pas.c` | 补回 kit 的 `liuqin_audio_*` 状态机 / `devm_liuqin_audio_pm_register()`（冲突时整文件取了 7.4，导致 apr.ko / q6apm.ko undefined） |
| `sound/soc/qcom/qdsp6/q6dsp-lpass-clocks.c` | 补回 `q6dsp_clock_recover()` 与 off/online 重放逻辑（同上，q6prm 需要） |

**7.4 重要结构变化**：panel bridge 代码从 `drivers/gpu/drm/bridge/panel.c` 搬到了
`drivers/gpu/drm/drm_panel.c`，`drm_bridge_to_panel_bridge()` 不再存在，改用
`drm_bridge_to_panel()`；`drm_bridge_is_panel` 的声明在 `drm_panel.h`。
所以 `drm_bridge.h` 里那批 kit 函数不是丢了，而是要按 7.4 的新位置移植。

**modpost 阶段**：编译 0 error 后仍会跑 `Module.symvers`/modpost；如果冲突文件里
有 kit 新增的导出函数没补回，会报 `ERROR: modpost: ... symbol '...' undefined!`。
已把 kit 在此类冲突文件中新增、且被其他文件引用的函数/数据逐项补回
（本次为 audio 的 4 个 `liuqin_audio_*` + `q6dsp_clock_recover`）。

---

## 4. 其它已发布的成果 / 未完成项

- **方案 B**：`Xiaomi-Pad-6-Pro-steamos` 的 `v0.2.4-chromaos-kernel-736` = kit 7.3.6 树按
  `package-chroma.sh` 打包（Image 63,248,896、dtb 134,067、modules 6,215,175）。
  `chromaos-build.yml` 有 `kernel_pkg_release` 输入可以直接用。
- **FydeOS 镜像**：`v0.7.3-chromaos-liuqin`（含 rootfs-overlay ALSA UCM、early_modules ath11k、UEFI 7z 固件）。
  通用刷机手册：`/sdcard/Download/DSH-Go/小米平板6Pro-刷FydeOS-通用手册.md`（仓库 `docs/chromaos-flash-guide.md`）。
  **全部没在真机启动过**。
- **Zaviya v0.7.9-zaviya-wifi**：Wi-Fi 版（ATH11K=m），真机 Wi-Fi 是否起来**尚未验证**；
  排查入口 `/var/log/liuqin-wifi.log`（liuqin-wifi-bringup.service 写的）。
- 主线内核 **v0.3 未真机启动过**。

---

## 5. 踩过的坑（避免重复）

1. **fastboot 必须 30.0.5**（37.x 刷大镜像会 std::bad_alloc）
2. Recv Recovery：`fastboot boot installer.img`（installer.img 在 v0.7.9 release）；ADB 要拔插一次 USB-C
3. UFS 只读封存：Recovery 里先 `/usr/bin/python3 -I -B /run/blkro.py rw /dev/sda /dev/sda36`
4. 7 天工件过期：kernel-out / rec-installer 改走 **Release 资产**；installer 有回退逻辑
5. ChromaOS 的 `TASK=verify` 要 `sudo`（内部 losetup）；`device.yaml` 和 `boards/*.yaml` 的
   `kernel.version` 必须和实际 kernelrelease 同步，否则模块被 prune
6. kit 内核编译要 `scripts/config -d LOCALVERSION_AUTO`，并把 `native-display.config`
   （KTZ8866=y）和 `debian.config`（ATH11K=m）追加到 .config
7. Zaviya 的 `steamos-manager.service` 用户级单元要 mask；Steam 要解包；
   触摸屏矩阵按会话切换（`liuqin-touch-mode`）
8. ChromaOS 面板/显示：主线 nt36532 不认 liuqin → 用 kit 版；`display.patch` 里已解决
   `drm_panel.h` / `drm_mipi_dsi.h` 字段
9. git push 常 TLS 超时 → 重试、或用 Contents API 改文件
10. 三方合并的冲突文件整文件保留 7.4 后，**一定要检查 kit 在其中的新增导出函数/数据**
    （本次 audio PAS / q6dsp 就因此到了 modpost 才暴露 undefined）
11. 7.4 的 panel bridge 在 `drm_panel.c`，不在 `bridge/panel.c`；移植时别找错文件
12. 触发 GitHub Actions 用 `/root/.liuqin-token`（旧 `/root/.sp-token` 会 403）

---

## 6. 关键文件速查

- `liuqin-linux/.github/workflows/build-full.yml` —— **全量移植正式构建**（编译 + 打包 + Release）
- `liuqin-linux/.github/workflows/build.yml` —— 旧增量路线（备用）
- `liuqin-linux/patches/port-7.4-api.patch` —— 手工 7.4 API 适配（本轮的关键补丁）
- `liuqin-linux/patches/display.patch` —— 增量路线验证过的显示栈补丁
- `liuqin-linux/README.md` —— 移植清单与状态（每次进展都更新这里）
- `liuqin-linux/dts/`：`sm8475.dtsi`、`sm8475-xiaomi-liuqin.dts`、`sm8450.dtsi.patch`
- `liuqin-linux/drivers/`：覆盖层（增量路线用）
- `liuqin-linux/register/`：Kconfig/Makefile 追加片段
- `liuqin-linux/config/`：kit 的配置片段

查看 CI 日志：`https://api.github.com/repos/<owner>/<repo>/actions/runs/<id>/logs`（用 token 下载 zip 解压）

---

## 7. 下一步（真机验证）

1. 用 `build-full` 的 v0.3 产物 + `package-chroma.sh` 或 boot.img 打包，真机启动；
2. 串口 / ADB 抓日志，定位第一个卡点；
3. 逐项验证：显示（nt36532 + live refresh）、触控/笔（nt36523 + nanosic）、
   音频（q6apm/wcd938x / liuqin_audio 状态机）、USB-C DP（首帧音频链路）、
   Wi-Fi（ath11k 7.4 合并后版本）、相机（iris/camss/imx596 等）、指纹（fpc1020）；
4. 修一项就由 `build-full` 重编，不留「编不过」的技术债。

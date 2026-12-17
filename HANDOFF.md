# 小米平板 6 Pro（liuqin）Linux 移植 —— 交接文档

> 生成时间：2026-12-17 · 用于新会话继续工作
> 设备：Xiaomi Pad 6 Pro（liuqin，SM8475，Adreno 730），bootloader 已解锁

---

## 1. 三条线，别搞混

| 项目 | 仓库 | 状态 |
| --- | --- | --- |
| Zaviya（SteamOS/Arch） | zhao20100913/Xiaomi-Pad-6-Pro-steamos | 已发布 v0.7.8 / v0.7.9（Wi-Fi 版） |
| FydeOS/ChromaOS 移植 | 同上 | 镜像 v0.7.1 / v0.7.2 / v0.7.3 已出，**未上机** |
| 主线内核（**当前主线任务**） | zhao20100913/liuqin-linux | 增量路线 v0.2 编过已发；全量移植 **卡在 41 个 API 冲突** |

**当前目标**：把 `wkai343/liuqin-linux-kit` 的 liuqin 全部驱动/改动移植到主线 **v7.4-rc6**
（能照搬照搬，差异大照 kit 重写主线版）。目标认定：直到 Image+dtb+modules 编译通过并发布
Release，**唯一未完成项只能是「未在真机验证」**。

**当前未达成**：还剩 41–42 个 7.3.6→7.4 头文件 API 漂移的编译错误，需要逐条手工合并。

---

## 2. 工作环境与 token（新会话先看这里）

- 工作目录 `/root/workspace`：
  - `sk/` = `Xiaomi-Pad-6-Pro-steamos` 的工作副本（Zaviya + ChromaOS，含 `scripts/`、`chromaos/`、`.github/workflows/`）
  - `lk/` = `liuqin-linux-kit` 的 clone（补丁在 `build/kernel/patches/linux-7.3/`，配置在 `build/kernel/configs/`，source.json 里有 100 个补丁列表）
  - `liuqin-linux/` = 主线内核仓库工作副本
- Token：
  - `/root/.liuqin-token` → 可写 `liuqin-linux`（新 PAT）
  - `git config remote.origin.url`（在 sk 里）里嵌着可写 steamos 仓库的 `x-access-token:github_pat_…`
  - `/root/workspace/.gh/env` 的 `GH_TOKEN` = 只读
  - `/root/.sp-token` = 有 actions:write，用于 dispatch
- 网络：GitHub 经常超时/TLS 中断，**重试 / 用 Contents API**；kernel.org clone 能过

---

## 3. liuqin-linux 现状（重点）

### 3.1 能用的路线：`build.yml`（增量）
最新 Release **`v0.2-mainline-v7.4-rc6`**（Image 63.8 MB、`sm8475-xiaomi-liuqin.dtb` 124 KB、
`modules.tar.zst` 6.26 MB、`kernel.release`）。

工作流做的事：
1. clone 主线 v7.4-rc6
2. 拷 `dts/sm8475.dtsi` + `dts/sm8475-xiaomi-liuqin.dts`（从 kit 补丁抽出）
3. 取 **7.3.6 的 `sm8450.dtsi`** + 套 `dts/sm8450.dtsi.patch`（主线缺 `iris` 等节点）
4. 铺 `drivers/` 覆盖层 + `register/` 里的 Kconfig/Makefile 注册
5. 套 `patches/qcom-scm-qseecom.patch`（含 `TEE_IMPL_ID_QSEECOM=5` 补丁）
6. 套 `patches/display.patch`（kit 的 drm/msm dsi + drm_panel + drm_panel.h + drm_mipi_dsi.h）
7. 配置 = kit 的 `linux-7.3-preserve` + `native-display` + `debian` + `custom-zram`
8. `make Image dtbs modules` → 打包 → Release

已编进内核的 liuqin 驱动：
`pinctrl-sm8475`、`nt36523` 触控、`hid-nanosic`、`SENSORS_FPC1020_SPI`、`PHY_QCOM_I2C_EUSB2_REPEATER`、
`qseecom`（TEE）、显示栈（kit 版 nt36532 面板 + dsi_manager/phy/host + drm_panel 字段）。

⚠️ 注意：主线的 `panel-novatek-nt36532.c` 只认 `xiaomi,piano-nt36532` / `csot,ppc100hb1-1`，
**不认 liuqin 的 `xiaomi,pipa-nt36532`**，所以必须用 kit 版面板驱动（已在覆盖层里）。

### 3.2 实验路线：`merge-port.yml`（全量移植）
以 v7.3.6 为基线，把 kit 打完 100 个补丁的树与 v7.4-rc6 做逐文件三方合并
（`git merge-file`），然后编译。

- 274 个改动文件：166 自动合并 / 54 新建 / 26 冲突 / 1 跳过
- 冲突策略：**保留主线 7.4 文件**；显示栈文件恢复后套已验证的 `display.patch`；
  imx596.c、dp_display.c、dp_panel.c 回退主线
- 结果：**41–42 个编译错误**（最好状态）

其它试过更差的：head 文件 fuzz（960）、hunk 部分应用（149）、冲突取 kit 侧（100+）、
回退 imx596/dp（42）。

### 3.3 剩下的 41 个错误（新会话从这里接）

全是 7.3.6 → 7.4 的 API 漂移：

| 符号 | 需要改哪里 |
| --- | --- |
| `mipi_dsi_host_ops.get_refresh_rate`、`MIPI_DSI_MODE_LIVE_VFP` | `include/drm/drm_mipi_dsi.h`（kit 有，7.4 没） |
| `drm_panel_funcs.{prepare,apply}_live_refresh`、`recover_touch`、`finish_touch_recovery` | `include/drm/drm_panel.h` |
| `drm_panel_bridge_live_refresh_{begin,end,apply}`、`drm_bridge_is_panel`、`get_first_frame_cookie`、`complete_first_frame` | `include/drm/drm_bridge.h` / `drivers/gpu/drm/drm_bridge.c` |
| `pwrseq_target_data.set_retention` | `include/linux/pwrseq/provider.h` + `pwrseq-qcom-wcn.c` |
| v4l2 subdev 回调多了 `client_info` 参数 | `drivers/media/i2c/imx596.c`（已回退主线，但可能还要看别处） |
| `msm_dp_panel_get` 签名、`struct msm_dp.audio_enabled` | `drivers/gpu/drm/msm/dp/dp_display.c` / `dp_panel.c`（已回退主线） |

**建议做法**：对每个头文件，以 7.4 版本为底，手工把 kit 新增的字段/声明加进去（**不要整文件换成 kit 的**，
也不要 fuzz 整文件——都会引入更糟的错误），然后改调用方（kit 面板驱动、`dpu_encoder.c`、`dpu_kms.c`、
`nt36xxx.c`、`pwrseq-qcom-wcn.c`）成 7.4 风格。

修完后：把 merge-port 的三方合并逻辑转成正式 build 工作流，发布新 Release，更新 README 的移植清单。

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
- 主线内核**未真机启动过**。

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
8. ChromaOS 面板/显示：主线 nt36532 不认 liuqin → 用 kit 版；`include/drm/drm_panel.h` 缺
   backlight 字段、`dsi.h` 缺原型、`include/drm/drm_mipi_dsi.h` 缺 kit 字段（这三处已在
   display.patch 里解决）
9. git push 常 TLS 超时 → 重试、或用 Contents API 改文件

---

## 6. 关键文件速查

- `liuqin-linux/.github/workflows/build.yml` —— 增量路线（能出包）
- `liuqin-linux/.github/workflows/merge-port.yml` —— 全量合并实验（41 错误）
- `liuqin-linux/.github/workflows/bulk-port.yml` —— fuzz 探测（保留，结论 885 错误）
- `liuqin-linux/README.md` —— 移植清单与状态（每次进展都更新这里）
- `liuqin-linux/dts/`：`sm8475.dtsi`、`sm8475-xiaomi-liuqin.dts`、`sm8450.dtsi.patch`
- `liuqin-linux/drivers/`：覆盖层（pinctrl-sm8475、nt36523、hid-nanosic、fpc1264、eusb2 phy、tee/qseecom、panel-novatek-nt36532.c、msm/dsi/dsi_cmd_batch.h）
- `liuqin-linux/patches/`：`display.patch`、`qcom-scm-qseecom.patch`
- `liuqin-linux/register/`：Kconfig/Makefile 追加片段
- `liuqin-linux/config/`：kit 的配置片段

查看 CI 日志：`https://api.github.com/repos/<owner>/<repo>/actions/runs/<id>/logs`（用 token 下载 zip 解压）

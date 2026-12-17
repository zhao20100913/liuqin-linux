# liuqin-linux

Mainline-close Linux kernel for **Xiaomi Pad 6 Pro (liuqin, SM8475)**.

The kernel, DTS and config in this repo come from
[`wkai343/liuqin-linux-kit`](https://github.com/wkai343/liuqin-linux-kit) (the heavily
patched, non-mainline 7.3.6 tree). The goal here is to keep only what is needed for
liuqin and follow mainline Linux so it can be used by near-mainline distros
(Project ChromaOS / FydeOS and friends), where the boot flow and device model match
mainline.

## Layout

| Path | Content |
| --- | --- |
| `dts/sm8475-xiaomi-liuqin.dts` | liuqin board DTS (from kit's 0001 patch) |
| `dts/sm8475.dtsi` | SM8475 SoC DTSI (not in mainline) |
| `config/*.config` | kernel config fragments taken from kit (7.3.6) |
| `patches/port-7.4-api.patch` | 全量移植时手工补齐 7.4 API 漂移 |
| `.github/workflows/build-full.yml` | **全量移植正式构建**：三方合并 kit 100 补丁 + 编译 + Release |
| `.github/workflows/build.yml` | 旧增量路线（只覆盖部分驱动，保留作备用） |

## Status

- ✅ **2026-12-15**: v0.1 —— mainline **v7.4-rc6** + liuqin DTS/config 编译通过。
- ✅ **2026-12-16**: v0.2 —— 把 kit 的 liuqin 驱动移植进主线树并编进内核：
  `pinctrl-sm8475`、`nt36523` 触控、`hid-nanosic`（键盘/笔）、
  `SENSORS_FPC1020_SPI`（指纹 SPI 传输）、`PHY_QCOM_I2C_EUSB2_REPEATER`。
  Release [`v0.2-mainline-v7.4-rc6`](https://github.com/zhao20100913/liuqin-linux/releases/tag/v0.2-mainline-v7.4-rc6)。
- ✅ `qseecom`（`drivers/tee/qseecom`，TEE 客户端）：连同 kit 对 `qcom_scm` / `mdt_loader`
  的扩展（`patches/qcom-scm-qseecom.patch`）+ 主线 `tee.h` 里缺的 `TEE_IMPL_ID_QSEECOM=5`
  一起移植，v0.2 里已编译进内核。
- ✅ **2026-12-17**: v0.3 —— **全量移植**：把 kit 打完 100 个补丁的 7.3.6 树与主线
  **v7.4-rc6** 逐文件三方合并，并手工补齐 7.4 API 漂移；`Image`、
  `sm8475-xiaomi-liuqin.dtb`、`modules.tar.zst` 全部编译通过。
  Release [`v0.3-mainline-v7.4-rc6`](https://github.com/zhao20100913/liuqin-linux/releases/tag/v0.3-mainline-v7.4-rc6)。
- 修过的坑：主线没有 `iris`/`camcc` 等节点 → 构建时从 7.3.6 取 `sm8450.dtsi`
  并套上 kit 的节点补丁（`dts/sm8450.dtsi.patch`）。
- ⚠️ 只证明能编译；**没有在真机启动过**。

下一步（按优先级）：

1. 真机试启动 v0.3（配合 `package-chroma.sh` 或 boot.img 打包）看卡在哪，
   用串口 / ADB 抓日志；
2. 逐项验证显示、触控/笔、音频（q6apm/wcd938x）、USB-C DP、Wi-Fi（ath11k）、
   相机（iris/camss/imx596 等）、指纹；
3. 把真机发现的问题修回主线代码，每修一项就由 `build-full` 重新编译。

## Building

全量移植构建（推荐）：

1. Actions → **build-full** → Run workflow；
2. 填 `kernel_tag`（默认 `v7.4-rc6`）、`kit_ref`（默认固定到 kit commit
   `4142bd58…`，保证可复现）、`release_tag`（例如 `v0.3-mainline-v7.4-rc6`；
   留空则只编译上传 artifact，不发布）；
3. 产物：`Image`、`sm8475-xiaomi-liuqin.dtb`、`modules.tar.zst`（ChromaOS 布局
   `<kver>/…`）、`kernel.release`、`SHA256SUMS.txt`。

旧增量路线 `build.yml` 仍保留：push 到 `main` 或手动运行 `build`，只覆盖
`scripts/apply-liuqin-drivers.sh` 里的白名单驱动。

### 全量移植路线说明

路线：以 v7.3.6 为基线，把 kit 打完 100 个补丁的树与主线 v7.4-rc6 逐文件三方合并
（`build-full.yml`）。

- 274 个改动文件：166 自动合并、54 新文件直接拷、26 有冲突、1 跳过
- 冲突策略：保留主线 7.4 文件（API 新），只把 kit 的增量补丁干净套上去；
  显示栈文件改用已在增量路线验证过的 `patches/display.patch`，其余 API 漂移由
  `patches/port-7.4-api.patch` 手工补齐
- 试过用 fuzz 把头文件整套套到 7.4：错误从 41 涨到 960，已回退，所以逐条手工合并

`port-7.4-api.patch` 处理的主要漂移：

| 文件/API | 处理 |
| --- | --- |
| `drm_panel.h` / `drm_panel.c` | `prepare/apply_live_refresh`、`recover_touch`、`finish_touch_recovery`；panel bridge 的 live-refresh 与首帧 cookie 包装（7.4 已把 panel bridge 从 `drm_bridge.c` 搬进 `drm_panel.c`） |
| `drm_mipi_dsi.h` | `mipi_dsi_host_ops.get_refresh_rate`、`MIPI_DSI_MODE_LIVE_VFP` |
| `msm/dsi/{dsi_host,dsi_manager,dsi}.c` | kit 的 live VFP/HFP 时序切换与命令 DMA 调度（DPU 侧 `dpu_encoder.c` 已经调用）；以及 `get_refresh_rate` |
| `pwrseq/provider.h` / `core.c` | `pwrseq_target_data.set_retention`、`pwrseq_set_retention()` |
| `iris_platform_*` | SM8450 平台数据（VPU2 固件/解码格式/安全编码器字段）、`slice_caps` 等 7.4 新字段 |
| `imx596.c` | v4l2 subdev 回调新增的 `client_info` 参数 |
| `dp_display.*` / `dp_panel.h` | 恢复 7.4 的 `msm_dp_panel_get` 签名与 `audio_enabled`；在 7.4 DP 上补回首帧音频链路 |
| `qcom_q6v5_pas.c` / `q6dsp-lpass-clocks.c` | kit 的 `liuqin_audio_*` 状态机/PM 注册与 `q6dsp_clock_recover()` |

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
| `.github/workflows/build.yml` | build a mainline tag with the DTS/config above |

## Status

- ✅ **2026-12-15**: v0.1 —— mainline **v7.4-rc6** + liuqin DTS/config 编译通过。
- ✅ **2026-12-16**: v0.2 —— 把 kit 的 liuqin 驱动移植进主线树并编进内核：
  `pinctrl-sm8475`、`nt36523` 触控、`hid-nanosic`（键盘/笔）、
  `SENSORS_FPC1020_SPI`（指纹 SPI 传输）、`PHY_QCOM_I2C_EUSB2_REPEATER`。
  Release [`v0.2-mainline-v7.4-rc6`](https://github.com/zhao20100913/liuqin-linux/releases/tag/v0.2-mainline-v7.4-rc6)。
- ✅ `qseecom`（`drivers/tee/qseecom`，TEE 客户端）：连同 kit 对 `qcom_scm` / `mdt_loader`
  的扩展（`patches/qcom-scm-qseecom.patch`）+ 主线 `tee.h` 里缺的 `TEE_IMPL_ID_QSEECOM=5`
  一起移植，v0.2 里已编译进内核。
- 修过的坑：主线没有 `iris`/`camcc` 等节点 → 构建时从 7.3.6 取 `sm8450.dtsi`
  并套上 kit 的节点补丁（`dts/sm8450.dtsi.patch`）。
- ⚠️ 只证明能编译；**没有在真机启动过**。liuqin DTS 用到的不少驱动
  （ktz8866 背光、nanosic、q6apm 麦克风等）还只在 kit 的 7.3.6 里有，
  主线真正启动还需要把它们补进来。

下一步（按优先级）：

1. 真机试启动 v0.1（配合 `package-chroma.sh` 或 boot.img 打包）看卡在哪；
2. 把 kit 里仍在主线缺失的驱动逐个搬过来：
   ktz8866 背光 → drm/msm 显示 → audio (q6apm/wcd938x) → ath11k → 触控/笔；
3. 每搬一个就在 workflow 里编译 + verify。

## Building

Push to `main` or run the `build` workflow manually with a `kernel_tag`. Artifacts:
`Image`, `sm8475-xiaomi-liuqin.dtb`, `modules.tar.zst` (ChromaOS layout).


## 全量驱动移植（kit 100 补丁 → 主线 v7.4-rc6）当前状态

路线：以 v7.3.6 为基线，把 kit 打完 100 个补丁的树与主线 v7.4-rc6 逐文件三方合并
（`.github/workflows/merge-port.yml`）。

- 274 个改动文件：166 自动合并、54 新文件直接拷、26 有冲突、1 跳过
- 冲突策略：保留主线 7.4 文件（API 新），只把 kit 的增量补丁干净套上去；
  显示栈文件改用已在增量路线验证过的 `patches/display.patch`
- 试编译剩余错误：**41 个**（从最初 fuzz 套的 885 个降下来）

剩余错误集中在 kit 对 7.3.6 头文件做的扩展，7.4 变了：

| 文件/API | 问题 |
| --- | --- |
| `include/drm/drm_panel.h` | `drm_panel_funcs.{prepare,apply}_live_refresh`、`recover_touch`、`finish_touch_recovery` |
| `include/drm/drm_bridge.h` | `drm_panel_bridge_live_refresh_{begin,end,apply}`、`drm_bridge_is_panel`、`get_first_frame_cookie`、`complete_first_frame` |
| `include/drm/drm_mipi_dsi.h` | `mipi_dsi_host_ops.get_refresh_rate`、`MIPI_DSI_MODE_LIVE_VFP` |
| `include/linux/pwrseq/provider.h` | `pwrseq_target_data.set_retention` |
| `drivers/media/i2c/imx596.c` | v4l2 subdev 回调多了 `client_info` 参数 |
| `drivers/gpu/drm/msm/dp/*` | `msm_dp_panel_get` 签名、`struct msm_dp.audio_enabled` |

这些是真正的“API 漂移”手工活，下一步：把这些头文件的 kit 增量逐条并进 7.4 头文件，
或者给使用方（panel 驱动 / dpu 编码器 / nt36523 触控）改写 7.4 风格的调用。

试过用 fuzz 把头文件整套套到 7.4 上：错误反而从 41 涨到 960（hunk 错位），已回退。
所以这部分只能逐条手工合并，不能自动化。

**当前可交付的构建**是 `build.yml`（增量路线，编得过、有 Release）：
v0.2-mainline-v7.4-rc6，已含 DTS + pinctrl-sm8475 + nt36523 触控 + hid-nanosic +
fpc1020 + eUSB2 中继 + qseecom + 显示栈（nt36532 面板 / dsi / drm_panel 字段）。

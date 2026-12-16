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

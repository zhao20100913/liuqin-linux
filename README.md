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

Phase 0 — building the device tree and a first Image against mainline **v7.4-rc6**.

Expect that the kit DTS references bindings/drivers that only exist in kit's 7.3.6
tree; failures there are the work list for the next iterations.

## Building

Push to `main` or run the `build` workflow manually with a `kernel_tag`. Artifacts:
`Image`, `sm8475-xiaomi-liuqin.dtb`, `modules.tar.zst` (ChromaOS layout).

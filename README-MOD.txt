USB Display LowLag - experimental source-only driver
===================================================
Base: https://github.com/nebuloss/winusbdisplay
upstream ref 2cdca1d559e94c69ad83f2526744e4ce88ab726b
License: GPL-2.0; see LICENSE.

Target: the reported adapter VID:PID 345F:9132, whose actual chip
signature B7 16 0A identifies MS912C, 8 MB board, HDMI.
Goal: responsive desktop and pointer movement, not higher advertised Hz.

Changes:
- For slow links where a full repaint costs more than one transfer period,
  check availability of all buffers for a complete region before converting.
  Do not wait on USB while the output queue is congested.
- Preserve unsent damage and retry it from the latest desktop, including
  when the cursor stops moving and no new compositor frame arrives.
- Defer cursor sampling during congestion, and poll it before active
  desktop frames as well as idle frames.
- Retry pending desktop work sooner during congestion; keep both copies
  of the hardware picture in order, with no forced extra refresh modes.
- Advance idle-repair state only after a region was queued successfully.
- Preserve the upstream color format, ordinary mode list and firmware.
  There is no flash modification.

Tests: 129 portable C++ tests passed, zero failed, including five new
damage and queue tests. The Windows-specific display integration has NOT
been compiled or tested against physical hardware. No measured latency
reduction or actual 30 FPS is claimed. Faster pointer response is the
intended effect, not a measured result. Raw full-frame throughput remains
limited by the MS912C USB-2-family hardware.

THIS ZIP IS SOURCE, NOT AN INSTALLABLE DRIVER. The attempted local Windows
cross-build could not run because clang 19+ and the required Windows
toolchain were unavailable.

Building Windows x64:
Use Visual Studio 2022 C++ workload with matching Windows SDK and WDK
including the Visual Studio WDK extension. Extract this entire ZIP and
run BUILD-x64.cmd. It builds and tests without installing. The GitHub
Actions workflows are included as an alternate build route. Installation,
driver signing and removal are documented in usbdisplay/README.md.
Retain your original manufacturer driver and a separate recovery screen.
Do not turn off Secure Boot or driver signature enforcement.

# LowLag V2 – page refresh experiment

This branch builds on the first LowLag experiment for MS912C-class adapters.
Its focus is desktop/page navigation, not refresh-rate overclocking.

- Refine oversized dirty-rectangle claims with a bounded aligned 4x4 scan.
  When the actual changes are far apart, transmit separate regions only
  when their estimated USB transfer cost is strictly lower than the bounding
  rectangle. Dense changes retain the single-transfer path.
- Track only successfully queued changed subregions, and retry the unsent
  pixels if the queue becomes busy.
- Allow only one outstanding multi-period region in the slow-link queue,
  avoiding a second stale large page update. Small cursor updates keep
  the original LowLag admission.
- No new display modes, resolution changes, color-quality changes, or
  adapter firmware modifications.

135 local portable C++ tests passed, including six new page-refresh and
queue scenarios. These are synthetic tests, not measurements of real
desktop latency. Fully changed full-screen images remain bandwidth limited.
The Windows build is provided by GitHub Actions; physical hardware
compatibility and performance must be tested. The installer uses the
upstream self-signed certificate method, not Microsoft WHQL signing.
Keep the previous working installer and a separate display for recovery;
do not turn off Secure Boot or driver signature enforcement.

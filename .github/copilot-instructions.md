# GitHub Copilot instructions — Mix Aura Auto Tune 007

- Preserve the existing JUCE 8 / CMake VST3 project; do not generate a parallel plugin or remove existing DSP/licensing modules to make a build pass.
- When CI fails, read `AUTO_FIX_SUGGESTIONS.md`, then inspect the first/root error in the raw logs before proposing a patch.
- For DSP changes, add or update offline/audio-quality/realtime regression tests. Do not weaken click, continuity, pitch-error, latency or timeout thresholds without measured justification.
- `processBlock()` and every function it calls must remain real-time safe: no dynamic allocation, locks, blocking waits, filesystem/network access or license HTTP calls.
- The plugin must call only the existing Mix Aura HTTPS license intermediary. Never embed or commit Faaze keys, API credentials, signing seeds, private keys, access tokens or customer license keys. The server owns all provider credentials.
- Presets are broad tuning starting points, not voice clones. Do not claim the plugin reproduces any artist's voice. Keep formants preserved unless the user intentionally changes the formant controls.
- Do not automatically commit or push generated fixes. Present the patch and test evidence for review.

# Common Device Tree for HP MSM8996 (`msm8996-common`)

Shared LineageOS 17.1 device configuration for HP Butler MSM8996 devices:

- **HP Pro x3 (`raptor`)** — [android_device_hp_raptor](https://github.com/abobij/android_device_hp_raptor)
- **HP Elite x3 (`falkon`)** — [android_device_hp_falkon](https://github.com/abobij/android_device_hp_falkon)

## Architecture

- SoC: Qualcomm MSM8996 (Snapdragon 820) / Adreno 530 GPU / PMI8994 PMIC
- Common HAL wrappers: legacy QTI audio 2.0, camera 2.4, FPC fingerprint 2.1, GNSS 1.0, direct-sysfs PowerHAL, thermal 1.0, ANX7418 USB 1.0, QPNP LRA vibrator 1.3
- Device settings: `HpParts` (`org.hp.parts`) for LRA haptic waveform (`sine`/`square`) and FALKON display resolution toggle
- Encryption: File-based encryption (FBE) over `ext4` (`aes-256-xts:aes-256-cts`)
- Blob extraction: standard LineageOS `extract-files.sh` / `setup-makefiles.sh` via `proprietary-files.txt`

## Credits

- **Computershik73** — `falkon` hardware testing and EliteStereo speaker routing
- **DeadlyKPSS** — EliteStereo speaker routing
- **ReAct17e** — voice-call audio diagnosis and initial call-audio fix (`Earpiece` policy, ACDB routing, and `IQcRilAudio` bridge)

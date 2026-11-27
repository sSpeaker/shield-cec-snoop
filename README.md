# shield-cec-snoop

Linux kernel module for a rooted NVIDIA Shield TV (Tegra X1, kernel 4.9.141-tegra) that puts the HDMI-CEC
controller into **RX snoop mode**: it receives every frame on the CEC bus (e.g. TV <-> soundbar vendor commands)
instead of only frames addressed to the Shield or broadcast.

The Tegra CEC block has the `RX_SNOOP` bit (bit 15 of `HW_CONTROL`, base `0x70015000`; mainline Linux uses it
for "monitor all"), but NVIDIA's `tegra_cec` driver on the Shield doesn't expose it. In snoop mode the
controller still ACKs only its own logical addresses, so it does not impersonate other devices. The stock driver
keeps doing RX/TX; a 1 s worker re-applies the bit if the driver rewrites the register.

**Use together with [shield-cec-remap](https://github.com/sSpeaker/shield-cec-remap)**: without its filter,
Android would answer foreign frames with Feature Abort on behalf of the soundbar/TV and break CEC between them.

```sh
su -c insmod tegra_cec_snoop.ko            # snoop on   (write=0: dry run, only logs HW_CONTROL)
su -c logcat -s CECSNOOP                     # foreign frames as hex, e.g. 50:7A:05 = soundbar reports volume 5
su -c rmmod tegra_cec_snoop                  # snoop off
```

The module is not loaded at boot unless you add it to a Magisk `service.d` script.

## Build

`./build.sh` (Docker, arm64 host or emulation). The Shield kernel has unsigned module loading
(`CONFIG_MODULES=y`, no `MODULE_SIG`) with `MODVERSIONS`; `Module.symvers` holds CRCs taken from the
`__versions` sections of the stock modules in `/vendor/lib/modules`, and `vermagic` matches
`4.9.141-tegra SMP preempt mod_unload modversions aarch64`.

License: GPL-2.0.

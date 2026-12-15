# CCCI filesystem daemon

## Here be clanker

This daemon was originally made by Serlk with, as far as I can tell, a huge
amount of vibecoding. Despite this, though, it appears to me (Alex Richards)
that this seems to be the most complete and decent FOSS implementation of
`ccci-fsd`. Perhaps someone will recreate this with less vibecoding in the
future, but for now, it seems to work, and the code could be worse.

Considering that I just wanted to get this to work, I got my own clanker to look
over it (and patched a few things that stopped it working on my SHIFT5me), so it
is probably good enough to use.

## What this is

`ccci-fsd` is a userspace file server for integrated MediaTek modems that
use the CCCI filesystem protocol. It handles requests from the modem
firmware for files such as calibration data and non-volatile settings.
It serves a prepared filesystem tree through the kernel's CCCI character
device. Each device port supplies its own firmware and calibration files,
kernel interface, and service configuration.

The daemon reads factory inputs from `ro/` and keeps modem writes in a
separate `rw/` tree. It translates modem drive letters into paths inside
those trees and uses Linux `openat2()` to confine file lookups to them.

## Supported devices/chipsets

- **MT6878 (inc. Unihertz Titan 2 and CMF Phone 1)** The daemon originated in
  the Titan 2 port. [The CMF Phone 1 port uses the original daemon](https://github.com/rajmahavir/cmf-mainline/blob/main/docs/guide/04-rootfs.md#modem-helpers-serlks-titan2-tools)
  with its own service and filesystem preparation.
- **MT6797 (inc. SHIFT5me)**

Other MediaTek chipsets with similar/same protocols can likely be ported to this
quite easily. If you do, please submit patches to here!

## Build and test

On Linux, build `ccci-fsd` with `make`. Set `CC` and `LDFLAGS` to
cross-compile if needed.

Run the filesystem replay tests with `make CC=clang test`. The test target
uses Python 3, AddressSanitizer, and UndefinedBehaviorSanitizer.

## Run

With a configured kernel driver and a prepared root containing `ro/` and
`rw/`, pass the root and device node explicitly. The example uses the
Titan 2 node. The SHIFT5me driver exposes `/dev/mt6797-ccci-fs`.

```sh
./ccci-fsd -r /run/ccci-fsd -d /dev/ccci_fs
```

Use `-v` for verbose logging, or `-p` to refuse writes to the `X:` and `Y:`
protect drives. The daemon writes `journal.log` inside its configured
root. The replay mode takes a recorded request stream with `-R` and writes
its replies to the file specified with `-o`.

## Credits and licence

This repository extracts `tools/ccci-fsd` from [titan2-tools at `d3f83853`](https://github.com/Serlk/titan2-tools/tree/d3f83853e8f01f7ab197faa5756c0a5945d2cd7a/tools/ccci-fsd).

Thanks to Serlk for publishing the daemon and its tests, to the CMF Phone 1
port contributors for documenting its reuse, and to the wider community for the
relevant bringup work that came before this.

The code is licensed under GPL-2.0-or-later. See [LICENCE.md](LICENCE.md)
and the copyright notices in the source files.

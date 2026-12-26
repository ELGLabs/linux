.. SPDX-License-Identifier: GPL-2.0-only

OmegaPI on the Onion Omega2+ and Omega2S+
=========================================

The OmegaPI branch starts at Linux v7.4 and supports the MT7688 boards
with 128 MiB of RAM and 32 MiB of SPI NOR. The upstream Omega2+ device
tree remains available separately.

Board kernel
------------

Build in a case-sensitive Linux filesystem using a little-endian MIPS
cross compiler. To check the board configuration and device tree::

    export ARCH=mips CROSS_COMPILE=mipsel-linux-gnu-
    make omegapi_defconfig
    make dtbs

The board uses the MT7620 MMC controller with MT762x tuning. Port 0
remains available for Ethernet. The other PHY pads serve microSD. SPI
CS0 provides read-only calibration and MAC data to the network drivers.
SPI CS1 is available on the expansion header. The PWM0 and UART2 pin
groups are managed by the expansion driver.

To attach a 1-Wire master, use a free general-purpose GPIO with the
appropriate external pull-up and a separately powered sensor. Select
the line only after checking the circuit. Writing ``off`` unregisters
the master and releases the line. See
Documentation/ABI/testing/sysfs-kernel-omegapi-w1. GPIO19 is reserved
for Arduino Dock reset and cannot host a 1-Wire master on this profile.

The Debian image builder supplies the initramfs, wireless firmware and
root filesystem. It pins this repository by commit and builds the legacy
uImage and matching card files together. See the
`OmegaPI build guide <https://github.com/ELGLabs/OmegaPI/blob/main/docs/build.md>`_.
A bootloader pinned to a specific uImage checks its size and CRC. Keep
the existing boot set intact when trying a new kernel.

Test guest
----------

The separate omegapi_malta_defconfig enables CONFIG_OMEGAPI_MALTA_TEST.
It provides a simulated GPIO bank, Arduino Dock readback, I2C registers
and SPI transfers for the project's MIPS QEMU tests. The test option
depends on MIPS Malta and cannot be selected by the Ralink profile.

Provenance
----------

The MT762x SD timing and command changes and MT76x8 PWM clocks are
derived from Shiji Yang's OpenWrt ramips work. The original patch headers
and attributions are in the
`OmegaPI archive <https://github.com/ELGLabs/OmegaPI/tree/v0.1.0/patches>`_.
The remaining board support and test devices were integrated from that
OmegaPI revision.

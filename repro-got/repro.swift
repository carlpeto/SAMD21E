// Minimal reproducer: Embedded Swift emits R_ARM_GOT_PREL (GOT-relative /
// position-independent) relocations for calls to imported C functions on the
// static bare-metal target armv6m-none-none-eabi.
//
// Build:
//   swiftc -target armv6m-none-none-eabi \
//     -enable-experimental-feature Embedded -wmo -parse-as-library -Osize \
//     -import-bridging-header mmio.h -c repro.swift -o repro.o
//
// Then: readelf -r repro.o | grep R_ARM_GOT_PREL
//
// Expected (bug): one or more R_ARM_GOT_PREL relocations against reg_write.
// A static/absolute reloc model should instead use R_ARM_THM_CALL everywhere.

@_cdecl("run_steps")
public func run_steps(_ step: Int) {
    // A switch whose cases each issue several reg_write() calls. The optimizer
    // caches &reg_write in a register and reaches it via the GOT at some sites.
    switch step {
    case 1:
        reg_write(0x41004408, 16)
        reg_write(0x41004418, 16)
        reg_write(0x41004404, 0x200)
    case 2:
        reg_write(0x42000800, reg_read(0x42000800) | 2)
    default:
        break
    }
}

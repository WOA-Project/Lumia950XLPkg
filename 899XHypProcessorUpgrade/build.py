"""Build the standalone 899X HYP-Based Processor Upgrade payload."""

import argparse
import csv
import hashlib
import pathlib
import re
import struct
import subprocess
from dataclasses import dataclass

ROOT = pathlib.Path(__file__).resolve().parent
SOURCE = ROOT / "Src"
INCLUDE = ROOT / "Include"
GENERATED = ROOT / "Generated"


class Toolchain:
    def __init__(self, wsl=False, prefix="aarch64-linux-gnu-"):
        self.wsl = wsl
        self.prefix = prefix
        self.optional_flags = None

    def path(self, path):
        path = pathlib.Path(path).resolve()

        if self.wsl:
            return subprocess.check_output(
                ["wsl", "--exec", "wslpath", "-a", str(path)], text=True
            ).strip()
        return str(path)

    def run(self, tool, *args, capture=False, input_text=None):
        command = (["wsl", "--exec"] if self.wsl else []) + [
            self.prefix + tool,
            *map(str, args),
        ]

        if capture:
            return subprocess.check_output(command, text=True, input=input_text)
        subprocess.run(command, check=True, text=True, input=input_text)

    def flags(self):
        """Return FLAGS plus the OPTIONAL_FLAGS this compiler understands."""
        if self.optional_flags is None:
            # Check the compiler itself first, so that a missing or broken one
            # is reported instead of looking like an unsupported option.
            probe = ["-E", "-x", "c", "-"]
            self.run("gcc", *probe, capture=True, input_text="")
            command = (["wsl", "--exec"] if self.wsl else []) + [self.prefix + "gcc"]
            self.optional_flags = [
                flag for flag in OPTIONAL_FLAGS
                if subprocess.run(
                    [*command, flag, *probe], input="", text=True,
                    capture_output=True,
                ).returncode == 0
            ]
        return [*FLAGS, *self.optional_flags]


FLAGS = [
    "-march=armv8-a",
    "-mgeneral-regs-only",
    "-mstrict-align",
    "-mfix-cortex-a53-835769",
    "-ffreestanding",
    "-fno-builtin",
    "-fno-stack-protector",
    "-fno-pic",
    "-fno-pie",
    "-fno-unwind-tables",
    "-fno-asynchronous-unwind-tables",
    "-fno-jump-tables",
    "-Wall",
    "-Wextra",
    "-Werror",
    "-O2",
    "-std=gnu11",
]

# Newer GCCs turn atomics into libgcc calls unless told not to. Older ones, such
# as the Linaro 7.5.0 used by CI, always inline them and reject the option.
OPTIONAL_FLAGS = ["-mno-outline-atomics"]


@dataclass(frozen=True)
class MemoryRegion:
    name: str
    base: int
    size: int
    hob: str
    resource: str
    memory_type: str
    attributes: str


def read_memory_map(tools, path, platform, memory_4gb):
    source = path.read_text(encoding="utf-8")
    source, count = re.subn(
        r"^\s*#include\s+<Library/ArmLib\.h>\s*$", "", source, flags=re.MULTILINE
    )
    if count != 1 or re.search(r"^\s*#\s*include\b", source, re.MULTILINE):
        raise ValueError(f"{path}: expected the standalone UEFI map with only ArmLib.h")
    expanded = tools.run(
        "gcc", "-E", "-P", "-x", "c",
        f"-DSILICON_PLATFORM={platform}", f"-DMEMORY_4GB={int(memory_4gb)}",
        "-", capture=True, input_text=source,
    )
    match = re.search(
        r"\bgDeviceMemoryDescriptorEx\s*\[\s*\]\s*=\s*\{(.*?)\};",
        expanded, re.DOTALL,
    )
    if not match:
        raise ValueError(f"{path}: missing gDeviceMemoryDescriptorEx initializer")
    regions = []
    for row in re.findall(r"\{([^{}]*)\}", match[1]):
        fields = next(csv.reader([row], skipinitialspace=True))
        if len(fields) != 8:
            raise ValueError(f"{path}: expected eight descriptor fields: {row}")
        name, base, size, hob, resource, _, memory_type, attributes = (
            field.strip() for field in fields
        )
        base, size = int(base.rstrip("uUlL"), 0), int(size.rstrip("uUlL"), 0)
        if size:
            if base < 0 or size < 0 or base + size > 1 << 32:
                raise ValueError(f"{path}: invalid physical region {name}")
            regions.append(MemoryRegion(
                name, base, size, hob, resource, memory_type, attributes
            ))
    if not regions:
        raise ValueError(f"{path}: empty memory map")
    ordered = sorted(regions, key=lambda region: region.base)
    for previous, following in zip(ordered, ordered[1:]):
        if previous.base + previous.size > following.base:
            raise ValueError(f"{path}: overlapping regions {previous.name}/{following.name}")
    return regions


def memory_configuration(regions, full_regions):
    def named(name):
        matches = [region for region in regions if region.name == name]
        if len(matches) != 1:
            raise ValueError(f"Expected exactly one UEFI region named {name}")
        return matches[0]

    arena, display, stock = (named(name) for name in (
        "HLOS 2", "Display Reserved", "Hypervisor"
    ))
    size = 16 * 1024 * 1024
    if (
        arena.base % (2 * 1024 * 1024) or arena.size <= size or
        arena.hob != "AddMem" or arena.resource != "EFI_RESOURCE_SYSTEM_MEMORY" or
        arena.memory_type != "EfiConventionalMemory" or
        arena.attributes != "ARM_MEMORY_REGION_ATTRIBUTE_WRITE_BACK"
    ):
        raise ValueError("HLOS 2 must provide aligned, conventional WB RAM for the payload")
    if arena.base + size > stock.base + (1 << 27):
        raise ValueError("Payload arena is outside the stock HYP branch range")
    ordered = sorted(regions, key=lambda region: region.base)
    gaps = [
        (previous.base + previous.size, following.base)
        for previous, following in zip(ordered, ordered[1:])
    ]
    gaps = [
        ((base + 0x1FFFFF) & ~0x1FFFFF, limit) for base, limit in gaps
        if limit - ((base + 0x1FFFFF) & ~0x1FFFFF) >= 0x200000
    ]
    if not gaps:
        raise ValueError("UEFI map has no unused 2 MiB block for private store aliases")
    hole, _ = max(gaps, key=lambda gap: gap[1] - gap[0])
    ddr_limit = max(
        region.base + region.size for region in full_regions
        if region.resource == "EFI_RESOURCE_SYSTEM_MEMORY"
    )
    if ddr_limit % 0x200000 or stock.size < 0x9000 or stock.base != 0x06C00000:
        raise ValueError("Unsupported UEFI DDR limit or stock HYP region")
    constants = {
        "SOC899X_UPGRADE_BASE": arena.base,
        "SOC899X_UPGRADE_SIZE": size,
        "SOC899X_UPGRADE_LIMIT": arena.base + size,
        "SOC899X_FRAMEBUFFER_BASE": display.base,
        "SOC899X_FRAMEBUFFER_SIZE": display.size,
        "SOC899X_STOCK_HYP_BASE": stock.base,
        "SOC899X_DDR_HOLE_BASE": hole,
        "SOC899X_DEVICE_BASE": ddr_limit,
    }
    reclaimed = {"Subsys Reser. 1", "Subsy Res. 1/DHMS", "CNSS_DEBUG"}
    normal_types = {
        "EfiConventionalMemory", "EfiBootServicesCode", "EfiBootServicesData",
        "EfiRuntimeServicesCode", "EfiRuntimeServicesData", "EfiLoaderCode", "EfiLoaderData",
    }
    entries = []
    for region in ordered:
        policy = "Never"
        if region.name in reclaimed:
            policy = "Reclaimed"
        elif (
            region.hob == "AddMem" and region.memory_type in normal_types and
            region.resource in {"EFI_RESOURCE_SYSTEM_MEMORY", "EFI_RESOURCE_MEMORY_RESERVED"}
        ):
            policy = "Ram"
        elif (
            region.hob == "AddDev" and region.memory_type == "EfiMemoryMappedIO" and
            region.resource == "EFI_RESOURCE_MEMORY_MAPPED_IO" and
            region.attributes == "ARM_MEMORY_REGION_ATTRIBUTE_NONSECURE_DEVICE"
        ):
            policy = "Device"
        if policy != "Never" and (region.base | region.size) & 0xFFF:
            raise ValueError(f"{region.name}: eligible region must be page-aligned")
        if region == arena:
            entries.append(("899X HYP Upgrade", arena.base, size, "Never"))
            entries.append((arena.name, arena.base + size, arena.size - size, "Ram"))
        else:
            entries.append((region.name, region.base, region.size, policy))
    lines = ["/* Generated from the authoritative UEFI DeviceMemoryMap.h. */"]
    lines.extend(f"#define {name} 0x{value:08X}" for name, value in constants.items())
    lines.append("#define SOC899X_DEVICE_MEMORY_REGIONS(R) \\")
    lines.extend(
        f'  R("{name}", 0x{base:08X}, 0x{length:08X}, {policy})'
        + (" \\" if index + 1 < len(entries) else "")
        for index, (name, base, length, policy) in enumerate(entries)
    )
    return "\n".join(lines) + "\n"


def symbols(tools, elf):
    result = {}
    for line in tools.run(
        "nm", "-n", tools.path(elf), capture=True
    ).splitlines():
        fields = line.split()
        if len(fields) == 3:
            result[fields[2]] = int(fields[0], 16)

    return result


def compile_sources(tools, output, names, definitions=()):
    objects = []
    for name in names:
        obj = output / (pathlib.Path(name).stem + ".o")
        tools.run(
            "gcc",
            *tools.flags(),
            *definitions,
            "-I",
            tools.path(INCLUDE),
            "-c",
            tools.path(SOURCE / name),
            "-o",
            tools.path(obj),
        )
        objects.append(tools.path(obj))

    return objects


def verify_hyp(path, platform):
    data = path.read_bytes()
    if data[:6] != b"\x7fELF\x02\x01":
        raise ValueError("Expected a little-endian ELF64 HYP image")

    header = struct.unpack_from("<16sHHIQQQIHHHHHH", data)
    segments = [
        struct.unpack_from("<IIQQQQQQ", data, header[5] + i * header[9])
        for i in range(header[10])
    ]

    def read(address, size):
        for kind, _, offset, _, pa, length, _, _ in segments:
            if kind == 1 and pa <= address and address + size <= pa + length:
                return data[
                    offset + address - pa : offset + address - pa + size
                ]

        raise ValueError(f"Unmapped HYP address {address:#x}")

    for address in (0x06C08C00, 0x06C08E00):
        if read(address, 4) != struct.pack("<I", 0xA9BF03FE):
            raise ValueError(f"Unexpected vector entry at {address:#x}")

    for address in (0x06C08820, 0x06C088A0):
        if any(read(address, 0x60)):
            raise ValueError(f"HYP vector padding at {address:#x} is not empty")

    target = 0x06C07184 if platform == 8992 else 0x06C07504
    address = 0x06C08C28
    word = 0x54000000 | ((((target - address) // 4) & 0x7FFFF) << 5)
    if read(address, 4) != struct.pack("<I", word):
        raise ValueError("HYP platform/dispatcher fingerprint mismatch")

    print(
        f"HYP fingerprint verified ({platform}): "
        f"{hashlib.sha256(data).hexdigest()}"
    )


def byte_array(name, data):
    lines = [f"static const unsigned char {name}[] = {{"]

    for offset in range(0, len(data), 16):
        lines.append(
            "  "
            + ", ".join(f"0x{x:02x}" for x in data[offset : offset + 16])
            + ","
        )

    return "\n".join([*lines, "};", ""])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--platform", type=int, choices=(8992, 8994), required=True
    )
    parser.add_argument("--memory-4gb", action="store_true")
    parser.add_argument(
        "--advertise-emulated", action="store_true",
        help="Report emulated LSE/LRCPC in the ID registers (slower; for "
        "software that refuses to run without them)",
    )
    parser.add_argument("--wsl", action="store_true")
    parser.add_argument("--prefix", default="aarch64-linux-gnu-")
    parser.add_argument("--verify-hyp", type=pathlib.Path)
    parser.add_argument(
        "--memory-map", type=pathlib.Path,
        default=ROOT.parent / "Include" / "Configuration" / "DeviceMemoryMap.h",
        help="Authoritative UEFI memory map (data input; no EDK2 build required)",
    )
    parser.add_argument(
        "--diagnostics", action="store_true",
        help="Include trap logs/counters, stall detection and the fatal "
        "framebuffer panel (slower)",
    )
    args = parser.parse_args()

    if args.verify_hyp:
        verify_hyp(args.verify_hyp, args.platform)

    tools = Toolchain(args.wsl, args.prefix)
    profile = str(args.platform) + ("-4gb" if args.memory_4gb else "")
    output = GENERATED / profile
    output.mkdir(parents=True, exist_ok=True)
    regions = read_memory_map(tools, args.memory_map, args.platform, args.memory_4gb)
    full_regions = regions if args.memory_4gb else read_memory_map(
        tools, args.memory_map, args.platform, True
    )
    suffix = "_4GB" if args.memory_4gb else ""
    (GENERATED / f"MemoryMap{args.platform}{suffix}.h").write_text(
        memory_configuration(regions, full_regions), encoding="ascii"
    )

    definitions = [
        f"-DSILICON_PLATFORM={args.platform}",
        f"-DMEMORY_4GB={int(args.memory_4gb)}",
        f"-DHYP_DIAGNOSTICS={int(args.diagnostics)}",
        f"-DHYP_ADVERTISE_EMULATED={int(args.advertise_emulated)}",
    ]
    objects = compile_sources(
        tools,
        output,
        [
            "Emulate.c",
            "Vector.c",
            "Atomic.S",
            "Memory.c",
            "Patches.c",
            "Features.c",
            "FastPath.c",
            "Runtime.c",
            "Store.c",
            *(["Diagnostics.c"] if args.diagnostics else []),
            "Entry.S",
        ],
        definitions,
    )
    linker_script = output / "Payload.ld"
    tools.run(
        "gcc", "-E", "-P", "-x", "c", *definitions,
        "-I", tools.path(INCLUDE),
        tools.path(SOURCE / "Payload.ld"), "-o", tools.path(linker_script),
    )
    elf = output / "ProcessorUpgrade.elf"
    tools.run(
        "gcc",
        "-nostdlib",
        "-static",
        "-no-pie",
        "-Wl,--build-id=none",
        "-Wl,-T," + tools.path(linker_script),
        *objects,
        "-o",
        tools.path(elf),
    )

    addresses = symbols(tools, elf)
    payload = output / "Payload.bin"
    tools.run(
        "objcopy",
        "-O",
        "binary",
        "-j",
        ".text",
        "-j",
        ".rodata",
        "-j",
        ".data",
        tools.path(elf),
        tools.path(payload),
    )

    shims = []
    for section, name in (
        (".shim.entry", "HypShim"),
        (".shim.return", "HypReturnShim"),
    ):
        shim = output / (name + ".bin")
        tools.run(
            "objcopy",
            "-O",
            "binary",
            "-j",
            section,
            tools.path(elf),
            tools.path(shim),
        )
        shims.append((name, shim.read_bytes()))

    header = [
        "/* Generated by 899XHypProcessorUpgrade/build.py; do not edit. */",
        f"#if SILICON_PLATFORM != {args.platform} || "
        f"MEMORY_4GB != {int(args.memory_4gb)}",
        "#error 899X HYP-Based Processor Upgrade platform/memory configuration mismatch",
        "#endif",
    ]
    for name in (
        "HypInitialize",
        "HypSync64",
        "HypSync32",
        "HypWake",
        "HypFatalRecord",
        "HypEnd",
        *(["HypDiagnostics", "HypDisplayConfig"] if args.diagnostics else []),
    ):
        header.append(
            f"#define {name.upper()}_ADDRESS 0x{addresses[name]:08X}ULL"
        )

    header.append(f"#define HYP_DIAGNOSTICS {int(args.diagnostics)}")
    header.append(byte_array("HypPayload", payload.read_bytes()))
    for name, data in shims:
        header.append(byte_array(name, data))

    target = GENERATED / f"ProcessorUpgrade{args.platform}{suffix}.h"
    target.write_text("\n".join(header), encoding="ascii")
    print(
        f"Built {target}: payload {payload.stat().st_size} bytes, "
        f"shims {sum(len(data) for _, data in shims)} bytes, "
        f"reserved usage {addresses['HypEnd'] - addresses['HypStart']:#x}"
    )
    print(
        "Emulated LSE/LRCPC: "
        + ("advertised" if args.advertise_emulated else "hidden from ID registers")
    )
    print(
        "Diagnostics "
        + (f"{addresses['HypDiagnostics']:#x}, " if args.diagnostics
           else "disabled, ")
        + f"fatal record {addresses['HypFatalRecord']:#x}"
    )


if __name__ == "__main__":
    main()

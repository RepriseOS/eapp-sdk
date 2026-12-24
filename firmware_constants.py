# SPDX-License-Identifier: GPL-3.0-only
"""Read the host ABI for packaging and assembly from the same generated header."""

import re
import sys
from pathlib import Path

IMAGE_CONSTANTS = (
    "GameImage_Magic",
    "GameImage_MaxVersion",
    "GameImage_MaxEntries",
    "GameImage_LoadAddress",
    "GameImage_MaxBytes",
    "GameImageHeader_entries",
    "GameImageHeader_bytes",
    "GameImport_Tail",
)


def constants(header, names):
    values = {}
    text = Path(header).read_text().replace("\\\n", "")
    for line in text.splitlines():
        match = re.match(r"\s*#\s*define\s+(\w+)\b(.*)", line)
        if not match or match[1] not in names:
            continue
        name, raw = match.groups()
        if name in values:
            raise ValueError(f"{header}: duplicate {name}")
        if not re.fullmatch(r"0[xX][\da-fA-F]+|0|[1-9]\d*", raw.strip()):
            raise ValueError(f"{header}: invalid {name}")
        value = int(raw, 0)
        if value > 0xFFFFFFFF:
            raise ValueError(f"{header}: {name} exceeds one word")
        values[name] = value
    missing = sorted(set(names) - values.keys())
    if missing:
        raise ValueError(f"{header} lacks {', '.join(missing)}")
    return values


def image_constants(symbols):
    values = constants(symbols, IMAGE_CONSTANTS)
    size = values["GameImageHeader_bytes"]
    if not 0 < values["GameImageHeader_entries"] < size <= values["GameImage_MaxBytes"]:
        raise ValueError("invalid eApp image limits")
    return values


def import_constants(header):
    imports = Path(__file__).parent / "runtime/imports.def"
    interfaces = re.findall(
        r"^EAPP_IMPORT_INTERFACE\(\w+,\s*(\w+)\)", imports.read_text(), re.M
    )
    if not interfaces or len(set(interfaces)) != len(interfaces):
        raise ValueError("missing or duplicate eApp interface")
    names = {"GameAPIModule_NameBytes", "GameImport_Tail"}
    for interface in interfaces:
        names.update(
            f"GameAPI_{interface}_{key}"
            for key in ("Count", "Id0", "Id1", "Id2", "Id3")
        )
    return constants(header, names)


if __name__ == "__main__":
    try:
        if sys.argv[1] == "imports":
            for name, value in import_constants(sys.argv[2]).items():
                print(f"#define {name} {value:#x}")
        elif sys.argv[1] == "size":
            print(image_constants(sys.argv[2])["GameImageHeader_bytes"])
        elif sys.argv[1] == "image":
            values = image_constants(sys.argv[2])
            print(
                f"{values['GameImage_LoadAddress']:#x} {values['GameImage_MaxBytes']:#x}"
            )
        else:
            sys.exit("expected imports, size or image")
    except (ValueError, OSError) as exc:
        sys.exit(str(exc))

#!/usr/bin/env python3
"""Extract the six walkers' color, packed surface and normal JPEGs unchanged."""
import argparse
import json
from pathlib import Path
import struct

# These indices must stay in sync with the corresponding runtime character meshes.
MODELS = ("asian-woman", "black-man", "indian-man", "latina-woman",
          "man-in-hoodie", "woman-in-hoodie")
DESTINATION = Path(__file__).resolve().parents[1] / "Build" / "Crowd"


def images(source):
    data = source.read_bytes()
    if struct.unpack_from("<4sII", data) != (b"glTF", 2, len(data)):
        raise ValueError(f"{source} is not a complete glTF 2.0 binary")
    length, tag = struct.unpack_from("<I4s", data, 12)
    offset = 20 + length
    size, kind = struct.unpack_from("<I4s", data, offset)
    if tag != b"JSON" or kind != b"BIN\0" or offset + 8 + size > len(data):
        raise ValueError(f"Invalid GLB chunks in {source}")
    model = json.loads(data[20:offset])
    binary = memoryview(data)[offset + 8:offset + 8 + size]
    material, = model["materials"]
    pbr = material["pbrMetallicRoughness"]
    for group, slot, suffix in ((pbr, "baseColorTexture", ""), (pbr, "metallicRoughnessTexture", "_ORM"),
                                (material, "normalTexture", "_N")):
        index = group[slot]["index"]
        image = model["images"][model["textures"][index]["source"]]
        view = model["bufferViews"][image["bufferView"]]
        start = view.get("byteOffset", 0)
        jpeg = binary[start:start + view["byteLength"]].tobytes()
        if (image["mimeType"] != "image/jpeg" or view["buffer"] != 0 or
                len(jpeg) != view["byteLength"] or not jpeg.startswith(b"\xff\xd8") or
                not jpeg.endswith(b"\xff\xd9")):
            raise ValueError(f"Invalid embedded {slot} in {source}")
        yield suffix, jpeg


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path, nargs="?", default=Path.home() / "Downloads")
    root = parser.parse_args().directory
    DESTINATION.mkdir(parents=True, exist_ok=True)
    for index, name in enumerate(MODELS):
        for suffix, jpeg in images(root / f"realistic-young-{name}.glb"):
            target = DESTINATION / f"T_Walker{index}{suffix}.jpg"
            if not target.exists() or target.read_bytes() != jpeg:
                target.write_bytes(jpeg)
            print(f"{target.name:18s} {len(jpeg):8d} bytes")


if __name__ == "__main__":
    main()

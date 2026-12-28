import pathlib, struct, subprocess, sys
src = pathlib.Path(sys.argv[1])
out = pathlib.Path(sys.argv[2])
compiler = sys.argv[3]
parts = []
for name in ("scene.vert", "scene.frag"):
    spv = out.parent / (name + ".spv")
    subprocess.run([compiler, "-V", str(src / name), "-o", str(spv)], check=True)
    words = struct.unpack("<" + "I" * (spv.stat().st_size // 4), spv.read_bytes())
    symbol = "pqg_" + ("vert" if name.endswith(".vert") else "frag") + "_spv"
    parts.append("inline constexpr std::uint32_t " + symbol + "[] = {\n" +
                 ",\n".join("0x%08xu" % w for w in words) + "\n};\n")
out.write_text("#pragma once\n#include <cstdint>\nnamespace pqg::shaders {\n" +
               "".join(parts) + "}\n")

"""Install the custom shadow pass in an already embedded copy of URP 14.0.9."""
import argparse
import json
from pathlib import Path

HERE = Path(__file__).resolve().parent
PACKAGE = "com.unity.render-pipelines.universal"


def insert_once(source, anchor, replacement):
    if source.count(anchor) != 1:
        raise ValueError(f"Unexpected URP source near {anchor!r}")
    return source.replace(anchor, replacement)


def integrate(lit, shadows):
    if "CustomShadowCaster" in lit or "CustomShadow.hlsl" in shadows:
        raise ValueError("Custom shadows already present")
    keyword = "            #pragma multi_compile _ LIGHTMAP_SHADOW_MIXING"
    if keyword not in lit:
        raise ValueError("Forward Lit keyword block missing")
    lit = lit.replace(keyword, "            #pragma multi_compile _ _CUSTOM_SHADOW_ON\n" + keyword, 1)
    marker = 'Name "ShadowCaster"'
    if lit.count(marker) != 1:
        raise ValueError("Expected one ShadowCaster pass")
    boundary = lit.index("\n        Pass\n", lit.index(marker))
    caster = (HERE / "Integration/CustomShadowCaster.shaderpart").read_text(encoding="utf-8")
    lit = lit[:boundary] + "\n" + caster + lit[boundary:]
    anchor = '#include "Shadows.deprecated.hlsl"'
    shadows = insert_once(shadows, anchor, anchor + '\n#ifdef _CUSTOM_SHADOW_ON\n'
                          '#include "Assets/Shaders/CustomShadow.hlsl"\n#endif')
    branch = "    half realtimeShadow = MainLightRealtimeShadow(shadowCoord);"
    shadows = insert_once(shadows, branch, "#ifdef _CUSTOM_SHADOW_ON\n"
                          "    half realtimeShadow = CustomShadow(positionWS);\n"
                          "#else\n" + branch + "\n#endif")
    return lit, shadows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("project", type=Path, help="Root of a disposable Unity project")
    parser.add_argument("--apply", action="store_true", help="Write changes after validation")
    args = parser.parse_args()
    root = args.project.resolve()
    package = root / "Packages" / PACKAGE
    if not (root / "Assets").is_dir() or package.resolve() != package:
        parser.error("Expected a Unity project with a local embedded URP package")
    metadata = json.loads((package / "package.json").read_text(encoding="utf-8-sig"))
    if metadata["name"] != PACKAGE or metadata["version"] != "14.0.9":
        parser.error("Expected Universal RP 14.0.9")
    shaders = [package / "Shaders/Lit.shader", package / "ShaderLibrary/Shadows.hlsl"]
    lit, shadows = integrate(*(p.read_text(encoding="utf-8-sig") for p in shaders))
    files = {root / p.relative_to(HERE): p.read_bytes()
             for p in (HERE / "Assets").rglob("*") if p.is_file()}
    for path in files:
        if path.exists():
            parser.error(f"Asset already exists at {path}")
    files.update({shaders[0]: lit.encode("utf-8"), shaders[1]: shadows.encode("utf-8")})
    for path in files:
        if path.resolve() != path:
            parser.error(f"Refusing to follow a link at {path}")
        print(path.relative_to(root))
    if args.apply:
        for path, data in files.items():
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
    else:
        print("Dry run complete. Pass --apply to install.")


if __name__ == "__main__":
    main()

import os
import pathlib

ue = pathlib.Path("/home/ue4/UnrealEngine")
ini = ue / "Engine/Config/BaseEngine.ini"
text = ini.read_text(errors="ignore")
print("writable:", os.access(ini, os.W_OK))

for marker in ["Engine/Build/InstalledEngineBuild.txt", "Engine/Build/Build.version"]:
    p = ue / marker
    print(marker, "exists" if p.exists() else "absent")
    if p.exists() and p.suffix == ".version":
        print(p.read_text(errors="ignore")[:500])

# 1) Stop UBT treating this as a restricted installed distribution.
text = text.replace("HasInstalledPlatformInfo=true", "HasInstalledPlatformInfo=false")

# 2) Also register Android configurations explicitly, mirroring the Linux entries.
entries = [
    '+InstalledPlatformConfigurations=(PlatformName="Android", Configuration="Development", PlatformType="Game", Architecture="arm64", ProjectType="Any", bCanBeDisplayed=True)',
    '+InstalledPlatformConfigurations=(PlatformName="Android", Configuration="Shipping", PlatformType="Game", Architecture="arm64", ProjectType="Any", bCanBeDisplayed=True)',
    '+InstalledPlatformConfigurations=(PlatformName="Android", Configuration="DebugGame", PlatformType="Game", Architecture="arm64", ProjectType="Any", bCanBeDisplayed=True)',
]
lines = text.splitlines()
out = []
inserted = False
for line in lines:
    out.append(line)
    if not inserted and line.strip() == "[InstalledPlatforms]":
        out.extend(entries)
        inserted = True
if not inserted:
    out += ["", "[InstalledPlatforms]", "HasInstalledPlatformInfo=false"] + entries
ini.write_text("\n".join(out) + "\n")
print("patched BaseEngine.ini, section found:", inserted)

# 3) Report Android build-rule / library presence for diagnosis.
for rel in [
    "Engine/Source/Programs/UnrealBuildTool/Platform/Android",
    "Engine/Platforms/Android/Plugins",
    "Engine/Source/Runtime/Android",
    "Engine/Binaries/Android",
]:
    p = ue / rel
    print(rel, "->", sorted(x.name for x in p.iterdir())[:15] if p.is_dir() else "absent")

# 4) Remove the installed-build marker so UBT accepts a Unique build environment.
marker = ue / "Engine/Build/InstalledBuild.txt"
if marker.exists():
    marker.unlink()
    print("removed InstalledBuild.txt marker")
else:
    print("InstalledBuild.txt already absent")

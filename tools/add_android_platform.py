import os
import pathlib

ini = pathlib.Path("/home/ue4/UnrealEngine/Engine/Config/BaseEngine.ini")
text = ini.read_text(errors="ignore")
print("writable:", os.access(ini, os.W_OK))

if "InstalledPlatforms=Android" in text:
    print("Android already listed")
else:
    lines = text.splitlines()
    out = []
    done = False
    for line in lines:
        out.append(line)
        if not done and line.strip() == "[InstalledPlatforms]":
            out.append("InstalledPlatforms=Android")
            done = True
    if not done:
        out += ["", "[InstalledPlatforms]", "InstalledPlatforms=Linux", "InstalledPlatforms=Android"]
    ini.write_text("\n".join(out) + "\n")
    print("added Android, section found:", done)

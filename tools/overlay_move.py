import os
import shutil
import sys

src_root = sys.argv[1]
dst_root = sys.argv[2]
moved = 0
skipped = 0

for dirpath, dirnames, filenames in os.walk(src_root):
    rel = os.path.relpath(dirpath, src_root)
    dst_dir = dst_root if rel == "." else os.path.join(dst_root, rel)
    os.makedirs(dst_dir, exist_ok=True)
    for name in filenames:
        src = os.path.join(dirpath, name)
        dst = os.path.join(dst_dir, name)
        if os.path.exists(dst):
            skipped += 1
            os.remove(src)
        else:
            shutil.move(src, dst)
            moved += 1

print(f"overlay move {src_root} -> {dst_root}: moved={moved} skipped={skipped}")

Import("env")
import os
import shutil
import struct


def copy_btt_bin(source, target, env):
    bin_path = str(target[0])
    if not os.path.exists(bin_path):
        print("[post_rename_bin] Missing binary:", bin_path)
        return

    out_dir = os.path.join(env.subst("$PROJECT_DIR"), "build_out")
    os.makedirs(out_dir, exist_ok=True)
    out_path = os.path.join(out_dir, "BIGTREE_TFT35_V3.0_E3.TFT35Deck.bin")
    shutil.copy2(bin_path, out_path)

    size = os.path.getsize(out_path)
    with open(out_path, "rb") as f:
        header = f.read(8)
    sp, reset_vec = struct.unpack("<II", header)
    print(f"[post_rename_bin] Output: {out_path} ({size} bytes)")
    print(f"[post_rename_bin] Vector[0] SP    = 0x{sp:08X}")
    print(f"[post_rename_bin] Vector[1] Reset = 0x{reset_vec:08X}")


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", copy_btt_bin)

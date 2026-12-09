"""Builds the light-toy engine (the pad's own toy_logic.h) into btl_music/btl_toy.dll (.so off Windows). Needs g++."""
import os, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
NAME = "btl_toy.dll" if os.name == "nt" else "btl_toy.so"
OUT = os.path.join(HERE, "..", "btl_music", NAME)


def build():
    gxx = shutil.which("g++")
    if not gxx: raise SystemExit("g++ not found: it's needed to build the light engine")
    cmd = [gxx, "-std=c++17", "-O2", "-shared", "-o", OUT, os.path.join(HERE, "btl_toy.cpp")]
    cmd += ["-static", "-static-libgcc", "-static-libstdc++"] if os.name == "nt" else ["-fPIC", "-fvisibility=hidden"]
    subprocess.check_call(cmd)
    return OUT


if __name__ == "__main__":
    print(build())

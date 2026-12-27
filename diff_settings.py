import os
import shutil


def apply(config, args):
    version = os.environ.get("VERSION", "SAMPLER")
    cross = "mipsel-none-elf-" if shutil.which("mipsel-none-elf-objdump") else "mipsel-linux-gnu-"
    config["arch"] = "mipsel"
    config["baseimg"] = f"assets/{version}/main.exe"
    config["myimg"] = f"build/{version}/main.exe"
    config["mapfile"] = f"build/{version}/main.map"
    config["source_directories"] = [f"src/{version}", "src/common", "include"]
    config["objdump_executable"] = f"{cross}objdump"
    config["map_format"] = "gnu"
    config["build_command"] = ["make", f"VERSION={version}"]

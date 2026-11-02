# Copyright 2026 NXP
# SPDX-License-Identifier: BSD-3-Clause

"""Explicit binary dependencies, without compiler command wrappers."""

import os
from pathlib import Path
import shutil
import subprocess
import time

import pytest


SDK = Path(__file__).resolve().parents[2]
FUNCTIONS = SDK / "cmake/extension/function.cmake"
TOOLCHAINS = ["armgcc", "mdk", "iar", "riscvllvm", "xtensa", "codewarrior", "mcux"]


def run(*args):
    result = subprocess.run(args, capture_output=True, text=True, check=False)
    assert result.returncode == 0, result.stdout + result.stderr
    return result.stdout + result.stderr


@pytest.mark.parametrize("toolchain", TOOLCHAINS)
def test_dependency_declarations(tmp_path, toolchain):
    """Check the API contract, not availability of the selected compiler."""
    source, build = tmp_path / "source", tmp_path / "build"
    source.mkdir()
    (source / "CMakeLists.txt").write_text(f"""
cmake_minimum_required(VERSION 3.22)
project(BinaryInputs NONE)
include("{FUNCTIONS.as_posix()}")
set(CONFIG_TOOLCHAIN {toolchain})
add_custom_target(app)
set(MCUX_SDK_PROJECT_NAME app)
set(CMAKE_ASM_COMPILE_OBJECT original-command)
set_property(SOURCE input.S PROPERTY OBJECT_DEPENDS existing-object-input)
set_property(TARGET app PROPERTY LINK_DEPENDS existing-link-input)
mcux_add_binary_dependency(BINARY "images/custom image.bin" SOURCES input.S)
mcux_add_binary_dependency(BINARY "images/second.bin" SOURCES input.S)
mcux_add_binary_dependency(BINARY "images/link-only.bin")
get_source_file_property(object_inputs input.S OBJECT_DEPENDS)
get_target_property(link_inputs app LINK_DEPENDS)
file(WRITE "${{CMAKE_BINARY_DIR}}/dependencies.txt"
     "${{object_inputs}}\\n${{link_inputs}}\\n${{CMAKE_ASM_COMPILE_OBJECT}}\\n")
""", encoding="utf-8")
    run("cmake", "-S", str(source), "-B", str(build), "-G", "Ninja")
    image = (build / "images/custom image.bin").as_posix()
    second_image = (build / "images/second.bin").as_posix()
    link_image = (build / "images/link-only.bin").as_posix()
    assert (build / "dependencies.txt").read_text().splitlines() == [
        f"existing-object-input;{image};{second_image}",
        f"existing-link-input;{image};{second_image};{link_image}",
        "original-command",
    ]


def test_target_directory(tmp_path):
    source, build = tmp_path / "source", tmp_path / "build"
    child = source / "child"
    child.mkdir(parents=True)
    (child / "CMakeLists.txt").write_text("add_custom_target(consumer)\n", encoding="utf-8")
    (source / "CMakeLists.txt").write_text(f"""
cmake_minimum_required(VERSION 3.22)
project(BinaryInputs NONE)
include("{FUNCTIONS.as_posix()}")
add_subdirectory(child)
mcux_add_binary_dependency(TARGET consumer BINARY image.bin SOURCES input.S)
get_source_file_property(dependencies "${{CMAKE_CURRENT_SOURCE_DIR}}/input.S"
                         TARGET_DIRECTORY consumer OBJECT_DEPENDS)
file(WRITE "${{CMAKE_BINARY_DIR}}/dependencies.txt" "${{dependencies}}")
""", encoding="utf-8")
    run("cmake", "-S", str(source), "-B", str(build), "-G", "Ninja")
    assert (build / "dependencies.txt").read_text() == (build / "image.bin").as_posix()


@pytest.mark.parametrize("arguments", [
    "", "BINARY", "BINARY image.bin SOURCES", "BINARY image.bin UNKNOWN value",
    "BINARY image.bin TARGET absent",
])
def test_invalid_declarations_fail(tmp_path, arguments):
    (tmp_path / "CMakeLists.txt").write_text(f"""
cmake_minimum_required(VERSION 3.22)
project(BinaryInputs NONE)
include("{FUNCTIONS.as_posix()}")
add_custom_target(app)
set(MCUX_SDK_PROJECT_NAME app)
mcux_add_binary_dependency({arguments})
""", encoding="utf-8")
    result = subprocess.run(
        ["cmake", "-S", str(tmp_path), "-B", str(tmp_path / "build"), "-G", "Ninja"],
        capture_output=True, text=True, check=False)
    assert result.returncode != 0
    assert ("mcux_add_binary_dependency requires" in result.stderr
            or "does not exist" in result.stderr)


@pytest.mark.parametrize("toolchain", ["armgcc", "mdk"])
@pytest.mark.parametrize("generator", ["Ninja", "Unix Makefiles"])
@pytest.mark.parametrize("response", [False, True])
def test_actual_assembler_dependencies(tmp_path, toolchain, generator, response):
    if generator == "Unix Makefiles" and not shutil.which("make"):
        pytest.skip("GNU make is unavailable")
    root = os.environ.get("ARMGCC_DIR" if toolchain == "armgcc" else "MDK_DIR")
    if not root:
        pytest.skip(f"{toolchain} is not configured")
    compiler = Path(root) / (
        "bin/arm-none-eabi-gcc.exe" if toolchain == "armgcc"
        else "ARM/ARMCLANG/bin/armclang.exe")
    if not compiler.is_file():
        pytest.skip(f"{compiler} is unavailable")
    source, build = tmp_path / "source", tmp_path / "build"
    images = tmp_path / "images with spaces"
    source.mkdir()
    images.mkdir()
    image = images / "custom image.bin"
    second_image = images / "second.bin"
    image.write_bytes(b"A" * 16)
    second_image.write_bytes(b"B" * 16)
    header = source / "config.h"
    header.write_text("#define VALUE 1\n", encoding="utf-8")
    (source / "input.S").write_text(
        '#include "config.h"\n.section .rodata\n.byte VALUE\n'
        '.incbin "custom image.bin"\n.incbin "second.bin"\n', encoding="utf-8")
    flags = "--target=arm-arm-none-eabi -mcpu=cortex-m33 -Werror" if toolchain == "mdk" else ""
    (source / "CMakeLists.txt").write_text(f"""
cmake_minimum_required(VERSION 3.22)
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_ASM_COMPILER "{compiler.as_posix()}")
set(CMAKE_ASM_FLAGS "{flags}")
{"set(CMAKE_NINJA_FORCE_RESPONSE_FILE ON)" if response else ""}
project(BinaryInputs ASM)
include("{FUNCTIONS.as_posix()}")
add_library(app OBJECT input.S)
target_include_directories(app PRIVATE "{images.as_posix()}")
# Preserve a separately declared header dependency as well as binary inputs.
set_property(SOURCE input.S PROPERTY OBJECT_DEPENDS "{header.as_posix()}")
set(MCUX_SDK_PROJECT_NAME app)
set(CONFIG_TOOLCHAIN {toolchain})
mcux_add_binary_dependency(BINARY "{image.as_posix()}" SOURCES input.S)
mcux_add_binary_dependency(BINARY "{second_image.as_posix()}" SOURCES input.S)
file(GENERATE OUTPUT "${{CMAKE_BINARY_DIR}}/object.txt" CONTENT "$<TARGET_OBJECTS:app>")
""", encoding="utf-8")
    run("cmake", "-S", str(source), "-B", str(build), "-G", generator)
    run("cmake", "--build", str(build))
    obj = Path((build / "object.txt").read_text())
    assert b"A" * 16 in obj.read_bytes()
    for path, content in (
        (image, b"C" * 16),
        (second_image, b"D" * 16),
        (header, b"#define VALUE 2\n"),
        (image, b"A" * 16),
        (second_image, b"B" * 16),
    ):
        before = obj.read_bytes()
        time.sleep(1.1)
        path.write_bytes(content)
        run("cmake", "--build", str(build))
        assert obj.read_bytes() != before
        assert image.read_bytes() in obj.read_bytes()
        assert second_image.read_bytes() in obj.read_bytes()
    before = obj.stat().st_mtime_ns
    run("cmake", "--build", str(build))
    assert obj.stat().st_mtime_ns == before

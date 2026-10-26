# Copyright 2026 NXP
#
# SPDX-License-Identifier: BSD-3-Clause

"""Run with python -m pytest cmake/tests/test_config_mex.py from the SDK root."""

import subprocess
from pathlib import Path

import pytest


EXTENSION = Path(__file__).resolve().parents[1] / "extension"
MCUX = (EXTENSION / "mcux.cmake").read_text(encoding="utf-8")
DEFAULT_SELECTION = MCUX[
    MCUX.index("    # get full_project_board_port_path") :
    MCUX.index("    # Get custom prj.conf")
]


def write_mex(directory, core="cm33_core1", name="hello_world.mex"):
    directory.mkdir(parents=True, exist_ok=True)
    path = directory / name
    path.write_text(
        f'<configuration><common><cores selected="{core}">'
        '<core id="cm33_core0"/><core id="cm33_core1"/>'
        "</cores></common></configuration>",
        encoding="utf-8",
    )
    return path


def configure(tmp_path, commands, *, expect_success=True):
    source = tmp_path / "source"
    source.mkdir(exist_ok=True)
    build = tmp_path / "build"
    (source / "CMakeLists.txt").write_text(
        f"""
cmake_minimum_required(VERSION 3.30)
project(ConfigMex NONE)
include("{EXTENSION.as_posix()}/logging.cmake")
include("{EXTENSION.as_posix()}/function.cmake")
set(SdkRootDirPath "{tmp_path.as_posix()}")
set(board test_board)
set(__PROJECT_BOARD_PORT_PATH board)
set(MCUXPRESSO_CONFIG_TOOL_MEX_PATH stale CACHE STRING "" FORCE)
{commands}
file(WRITE "${{CMAKE_BINARY_DIR}}/selection.txt" "${{MCUXPRESSO_CONFIG_TOOL_MEX_PATH}}")
""",
        encoding="utf-8",
    )
    result = subprocess.run(
        ["cmake", "-S", str(source), "-B", str(build), "-G", "Ninja"],
        capture_output=True,
        text=True,
        check=False,
    )
    if expect_success:
        assert result.returncode == 0, result.stdout + result.stderr
        selection = (build / "selection.txt").read_text(encoding="utf-8")
    else:
        assert result.returncode != 0, result.stdout + result.stderr
        selection = ""
    return selection, result.stdout + result.stderr


def automatic(core="cm33_core1"):
    return f'set(core_id "{core}")\n{DEFAULT_SELECTION}'


def test_automatic_prefers_current_core(tmp_path):
    write_mex(tmp_path / "board", "cm33_core0")
    expected = tmp_path / "board" / "cm33_core1"
    write_mex(expected)
    selection, _ = configure(tmp_path, automatic())
    assert selection == expected.as_posix()


def test_automatic_does_not_search_sibling_core(tmp_path):
    write_mex(tmp_path / "board" / "cm33_core0", "cm33_core0")
    selection, _ = configure(tmp_path, automatic())
    assert selection == ""


def test_automatic_does_not_search_nested_directories(tmp_path):
    write_mex(tmp_path / "board" / "cm33_core1" / "another_example")
    selection, _ = configure(tmp_path, automatic())
    assert selection == ""


def test_automatic_accepts_matching_shared_mex(tmp_path):
    expected = tmp_path / "board"
    write_mex(expected)
    selection, _ = configure(tmp_path, automatic())
    assert selection == expected.as_posix()


@pytest.mark.parametrize("core", ["cm33_core0", ""])
def test_automatic_rejects_wrong_or_unspecified_core(tmp_path, core):
    write_mex(tmp_path / "board", core)
    selection, output = configure(tmp_path, automatic())
    assert selection == ""
    assert "WARNING:" in output


@pytest.mark.parametrize("location", ["board", "board/cm33_core1"])
def test_automatic_rejects_ambiguous_directory(tmp_path, location):
    directory = tmp_path / location
    write_mex(directory)
    write_mex(directory, name="other.mex")
    selection, output = configure(tmp_path, automatic())
    assert selection == ""
    assert "Multiple .mex files" in output


def test_automatic_ignores_directory_with_mex_suffix(tmp_path):
    (tmp_path / "board" / "not_a_file.mex").mkdir(parents=True)
    selection, _ = configure(tmp_path, automatic())
    assert selection == ""


def test_automatic_single_core_compatibility(tmp_path):
    expected = tmp_path / "board"
    write_mex(expected, "cm33_core0")
    selection, _ = configure(tmp_path, DEFAULT_SELECTION)
    assert selection == expected.as_posix()


def test_automatic_empty_core_id_compatibility(tmp_path):
    expected = tmp_path / "board"
    write_mex(expected, "cm33_core0")
    selection, _ = configure(tmp_path, automatic(""))
    assert selection == expected.as_posix()


def test_automatic_accepts_multiline_core_metadata(tmp_path):
    mex = write_mex(tmp_path / "board")
    mex.write_text(
        "<configuration><common><cores\n selected = 'cm33_core1'\n>"
        '<core id="cm33_core1"/></cores></common></configuration>',
        encoding="utf-8",
    )
    selection, _ = configure(tmp_path, automatic())
    assert selection == mex.parent.as_posix()


def test_automatic_rejects_missing_core_metadata(tmp_path):
    mex = write_mex(tmp_path / "board")
    mex.write_text("<configuration><common/></configuration>", encoding="utf-8")
    selection, output = configure(tmp_path, automatic())
    assert selection == ""
    assert "does not select a core" in output


def test_automatic_falls_back_to_matching_shared_mex(tmp_path):
    expected = tmp_path / "board"
    write_mex(expected)
    write_mex(expected / "cm33_core1", "cm33_core0")
    selection, output = configure(tmp_path, automatic())
    assert selection == expected.as_posix()
    assert "WARNING:" in output


def test_automatic_clears_stale_cache_when_missing(tmp_path):
    selection, _ = configure(tmp_path, automatic())
    assert selection == ""


def test_automatic_clears_stale_cache_without_board_port(tmp_path):
    selection, _ = configure(
        tmp_path,
        "unset(__PROJECT_BOARD_PORT_PATH)\n" + DEFAULT_SELECTION,
    )
    assert selection == ""


def test_automatic_does_not_reuse_previous_core_search_paths(tmp_path):
    write_mex(tmp_path / "board" / "cm33_core0", "cm33_core0")
    selection, _ = configure(
        tmp_path, automatic("cm33_core0") + automatic("cm33_core1")
    )
    assert selection == ""


def test_explicit_path_overrides_default(tmp_path):
    write_mex(tmp_path / "board")
    expected = tmp_path / "custom config"
    write_mex(expected)
    selection, _ = configure(
        tmp_path,
        automatic()
        + '\nmcux_add_config_mex_path(BASE_PATH "${SdkRootDirPath}" PATH "custom config")',
    )
    assert selection == expected.as_posix()


def test_explicit_relative_path(tmp_path):
    expected = tmp_path / "source" / "custom"
    write_mex(expected)
    selection, _ = configure(tmp_path, "mcux_add_config_mex_path(PATH custom)")
    assert selection == expected.as_posix()


def test_explicit_absolute_path(tmp_path):
    expected = tmp_path / "absolute config"
    write_mex(expected)
    selection, _ = configure(
        tmp_path, f'mcux_add_config_mex_path(PATH "{expected.as_posix()}")'
    )
    assert selection == expected.as_posix()


def test_explicit_missing_path_argument_clears_default(tmp_path):
    write_mex(tmp_path / "board")
    configure(
        tmp_path,
        automatic() + "\nmcux_add_config_mex_path()",
        expect_success=False,
    )
    cache = (tmp_path / "build" / "CMakeCache.txt").read_text(encoding="utf-8")
    assert "MCUXPRESSO_CONFIG_TOOL_MEX_PATH:STRING=" not in cache


@pytest.mark.parametrize("kind", ["missing", "empty", "multiple", "wrong_core"])
def test_invalid_explicit_path_clears_default_selection(tmp_path, kind):
    write_mex(tmp_path / "board")
    directory = tmp_path / "custom"
    if kind == "empty":
        directory.mkdir()
    elif kind == "multiple":
        write_mex(directory)
        write_mex(directory, name="other.mex")
    elif kind == "wrong_core":
        write_mex(directory, "cm33_core0")
    _, output = configure(
        tmp_path,
        automatic()
        + '\nmcux_add_config_mex_path(BASE_PATH "${SdkRootDirPath}" PATH custom)',
        expect_success=False,
    )
    cache = (tmp_path / "build" / "CMakeCache.txt").read_text(encoding="utf-8")
    assert "MCUXPRESSO_CONFIG_TOOL_MEX_PATH:STRING=" not in cache
    assert "ERROR:" in output


def test_explicit_rejects_mex_filename_instead_of_directory(tmp_path):
    mex = write_mex(tmp_path / "custom")
    _, output = configure(
        tmp_path,
        f'mcux_add_config_mex_path(PATH "{mex.as_posix()}")',
        expect_success=False,
    )
    assert "not a directory" in output


def test_explicit_clears_shadowing_normal_variable(tmp_path):
    expected = tmp_path / "custom"
    write_mex(expected)
    selection, _ = configure(
        tmp_path,
        'set(MCUXPRESSO_CONFIG_TOOL_MEX_PATH stale_normal)\n'
        'mcux_add_config_mex_path(BASE_PATH "${SdkRootDirPath}" PATH custom)',
    )
    assert selection == expected.as_posix()


def test_mex_content_change_reconfigures_selection(tmp_path):
    mex = write_mex(tmp_path / "board")
    selection, _ = configure(tmp_path, automatic())
    assert selection == mex.parent.as_posix()
    write_mex(mex.parent, "cm33_core0")
    result = subprocess.run(
        ["cmake", "--build", str(tmp_path / "build")],
        capture_output=True,
        text=True,
        check=False,
    )
    assert result.returncode == 0, result.stdout + result.stderr
    assert (tmp_path / "build" / "selection.txt").read_text(encoding="utf-8") == ""


def test_new_core_mex_reconfigures_selection(tmp_path):
    shared = tmp_path / "board"
    write_mex(shared)
    selection, _ = configure(tmp_path, automatic())
    assert selection == shared.as_posix()
    expected = shared / "cm33_core1"
    write_mex(expected)
    result = subprocess.run(
        ["cmake", "--build", str(tmp_path / "build")],
        capture_output=True,
        text=True,
        check=False,
    )
    assert result.returncode == 0, result.stdout + result.stderr
    assert (tmp_path / "build" / "selection.txt").read_text(
        encoding="utf-8"
    ) == expected.as_posix()


def test_removed_core_mex_reconfigures_shared_fallback(tmp_path):
    shared = tmp_path / "board"
    write_mex(shared)
    mex = write_mex(shared / "cm33_core1")
    selection, _ = configure(tmp_path, automatic())
    assert selection == mex.parent.as_posix()
    mex.unlink()
    result = subprocess.run(
        ["cmake", "--build", str(tmp_path / "build")],
        capture_output=True,
        text=True,
        check=False,
    )
    assert result.returncode == 0, result.stdout + result.stderr
    assert (tmp_path / "build" / "selection.txt").read_text(
        encoding="utf-8"
    ) == shared.as_posix()


def test_fixed_rejected_mex_reconfigures_selection(tmp_path):
    mex = write_mex(tmp_path / "board", "cm33_core0")
    selection, _ = configure(tmp_path, automatic())
    assert selection == ""
    write_mex(mex.parent)
    result = subprocess.run(
        ["cmake", "--build", str(tmp_path / "build")],
        capture_output=True,
        text=True,
        check=False,
    )
    assert result.returncode == 0, result.stdout + result.stderr
    assert (tmp_path / "build" / "selection.txt").read_text(
        encoding="utf-8"
    ) == mex.parent.as_posix()

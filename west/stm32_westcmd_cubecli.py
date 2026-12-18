# SPDX-FileCopyrightText: Copyright (c) 2025-2026 STMicroelectronics
# SPDX-License-Identifier: Apache-2.0
"""
west commands wrapping the STM32CubeCLI tool
"""
import shutil
import subprocess
from pathlib import Path
from west.manifest import Manifest

from stm32_westcmd_helpers import STM32Command

def find_hal_stm32_module(manifest: Manifest | None) -> tuple[Path | None, str | None]:
    HAL_STM32_MODULE_NAME = "hal_stm32"

    if manifest is None:
        return None, "no manifest available"

    if (projects := manifest.projects) is None:
        return None, "no projects in manifest"

    hal_stm32_prj = next((p for p in projects if p.name == HAL_STM32_MODULE_NAME), None)
    if hal_stm32_prj is None:
        return None, f"no project named {HAL_STM32_MODULE_NAME}"

    if hal_stm32_prj.abspath is None:
        return None, f"no path for project {HAL_STM32_MODULE_NAME}"

    return Path(hal_stm32_prj.abspath), None

class STM32CubeCLI:
    def __init__(self, working_directory: Path) -> None:
        if (stm32cubecli_exe := shutil.which("cube")) is None:
            raise FileNotFoundError("Could not find STM32CubeCLI in PATH")
        self._exe = stm32cubecli_exe
        self.working_directory = working_directory

    def has_manifest(self) -> bool:
        # 'cube bundle show --project' exits with status code 0 if the command's CWD
        # is a directory that contains a Cube project, with status code 1 otherwise.
        return self.call("bundle show --project", silence_stdout=True) == 0

    def call(self,
             cmd: str|list[str],
             timeout: float | None=10,
             silence_stdout: bool=False) -> int:
        exe_args = cmd.split() if isinstance(cmd, str) else cmd
        return subprocess.call([self._exe] + exe_args,
                               cwd=self.working_directory,
                               timeout=timeout,
                               stdout=subprocess.DEVNULL if silence_stdout else None
                               )

class STM32ToolsInstallCommand(STM32Command):
    """
    Installs STM32 tools listed in the manifest inside the hal_stm32 module
    (or the directory from which the command is run if it contains a manifest).

    The hal_stm32 manifest lists various tools useful in a Zephyr environment, such as
    STM32CubeProgrammer (used by ST runners "stm32cubeprogrammer" and "stlink_gdbserver"
    for flashing/debugging) and ST-Link GDB server (used by ST runner "stlink_gdbserver"
    for debugging).
    """
    INSTALL_URL = ("https://dev.st.com/stm32cube-docs/stm32cubecli/"
                   "latest/en/docs/markup/STM32CubeCLI_Getting_Started/"
                   "STM32CubeCLI_Installation.html")

    def __init__(self):
        super().__init__(
            'tools-install',
            'Installs STM32 tools used in Zephyr environment',
            self.__doc__,  # type: ignore
            accepts_unknown_args=False)

    def do_add_parser(self, parser_adder):
        parser = parser_adder.add_parser(self.name,
                                         help=self.help,
                                         description=self.description)
        return parser

    def do_run(self, args, unknown):
        # The hal_stm32 module contains a Cube project manifest with tool versions
        # that have been validated for a given release. If the user doesn't have
        # their own manifest in CWD, run commands from the HAL module directory
        # if possible to use that manifest.
        self.banner("Locating the STM32 HAL module (hal_stm32)")
        (hal_module_path, err)  = find_hal_stm32_module(self.manifest)
        if hal_module_path is None:
            self.wrn(f"Could not find STM32 HAL module: {err}")
            manifest_dir = Path.cwd()
        else:
            manifest_dir = hal_module_path

        try:
            cli = STM32CubeCLI(working_directory=manifest_dir)
        except FileNotFoundError:
            self.die(f"Could not find the STM32CubeCLI executable.\n"
                     f"Refer to {self.INSTALL_URL} for the installation procedure.")

        if not cli.has_manifest():
            self.die(f"No STM32CubeCLI manifest found in {cli.working_directory}")

        # Tools are listed in the hal_stm32 manifest; we just need to install them.
        # Downloads may take a while, so disable the timeout for this call.
        self.banner("Installing STM32 tools listed in the HAL module")
        status = cli.call("bundle install --project", timeout=None)
        if status != 0:
            self.die(f"STM32CubeCLI returned non-zero status {status}")

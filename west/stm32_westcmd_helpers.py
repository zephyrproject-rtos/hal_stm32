# SPDX-FileCopyrightText: Copyright (c) 2025-2026 STMicroelectronics
# SPDX-License-Identifier: Apache-2.0

from west.commands import WestCommand


class STM32Command(WestCommand):
    """
    Abstract base class for top-level STM32 west commands.

    Only top-level commands should inherit from this; custom subcommands should inherit
    from WestCommand instead (and be attached to an STM32Command).
    """


def SC_do_add_parser(self: WestCommand,
                     subparser_help_text: str,
                     subcommands: list[STM32Command],
                     parser_adder):
    """
    do_add_parser implementation for subclasses which adds subcommand parsers.
    """
    p = parser_adder.add_parser(self.name,
                                help=self.help,
                                description=self.description)

    sp = p.add_subparsers(dest='command',
                          required=True,
                          help=subparser_help_text)

    for sc in subcommands:
        sc.add_parser(sp)

    return p


def SC_do_run(self: WestCommand, args, unknown, subcommands: list[STM32Command]):
    """
    do_run implementation which dispatches to the appropriate subcommand.
    """
    assert self.topdir is not None, "Running in a workspace is required"

    chosen_sc = next((sc for sc in subcommands if args.command == sc.name))

    # Subcommands are created too early to have the correct verbosity.
    # Now that we have the proper value, propagate it to the chosen subcommand.
    chosen_sc.verbosity = self.verbosity

    chosen_sc.run(args, unknown, self.topdir, self.manifest, self.config)

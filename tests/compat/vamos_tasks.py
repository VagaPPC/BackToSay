#!/usr/bin/env python3
# vamos with support for the task that a 68k device starts for itself.
#
# Copyright (C) 2026 BackToSay contributors
# SPDX-License-Identifier: GPL-3.0-or-later
#
# vamos 0.10.2 runs tasks made by AddTask(), but an assertion accepts only the
# ones it made itself. It also never gives back the large blocks of a memory
# pool, as exec does. Same arguments as vamos. Run it with vamos's Python.
import sys

from amitools.vamos.lib.lexec.ExecLibCtx import ExecLibCtx
from amitools.vamos.lib.lexec.Pool import Pool


def set_cur_task_process(self, task, process):
    self.task = task
    self.process = process


ExecLibCtx.set_cur_task_process = set_cur_task_process

free_pooled = Pool.FreePooled


def free_pooled_and_puddle(self, mem, size):
    for puddle in self.puddles:
        if mem != 0 and size >= self.thresh and puddle.contains(mem, size):
            self.puddles.remove(puddle)
            puddle.__del__()
            return
    free_pooled(self, mem, size)


Pool.FreePooled = free_pooled_and_puddle

from amitools.tools.vamos import main  # noqa: E402

sys.exit(main())

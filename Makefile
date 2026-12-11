# SPDX-License-Identifier: GPL-3.0-only
# Mega Man 8 (Sega Saturn) on satrecomp. The rules are the toolkit's (satrecomp/build.mk).
# local.mk (not in git) can say where your disc image is:  DISC = /path/to/Mega Man 8 (USA).cue
# Without make (plain Windows), tools/dev.py does the same steps.
GAME ?= megaman8
SR ?= satrecomp
-include local.mk
include $(SR)/build.mk

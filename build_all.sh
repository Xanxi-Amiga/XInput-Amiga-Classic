#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
set -eu
python build_all.py
python package_release.py

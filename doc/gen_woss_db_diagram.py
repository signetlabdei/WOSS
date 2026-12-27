#!/usr/bin/env python3
# WOSS - World Ocean Simulation System -
#
# Copyright (C) 2009 2027 Federico Guerra
# and regents of the SIGNET lab, University of Padova
#
# Author: Federico Guerra - WOSS@guerra-tlc.com
#
# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License version 2 as
# published by the Free Software Foundation;
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program; if not, write to the Free Software
# Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

"""Regenerate doc/imgs/woss_db_diagram.png from doc/imgs/woss_db_diagram.dot.

Invoked automatically by any CMake build of the doc/ directory (custom target
`woss-db-diagram`, re-renders only when the .dot source is newer than the .png);
can also be run manually:  python3 doc/imgs/gen_woss_db_diagram.py
"""

import os
import subprocess
import sys

here = os.path.dirname(os.path.abspath(__file__))
dot_source = os.path.join(here, 'woss_db_diagram.dot')
png_path = os.path.join(here, 'imgs', 'woss_db_diagram.png')
# Optional first argument: path to the graphviz `dot` binary (CMake passes the
# path it resolved with find_program); defaults to `dot` on PATH.
dot_bin = sys.argv[1] if len(sys.argv) > 1 else 'dot'

try:
    subprocess.run([dot_bin, '-Tpng', '-o', png_path, dot_source], check=True)
except FileNotFoundError:
    sys.exit('graphviz `dot` not found; install graphviz to regenerate the diagram')
print('generated', png_path)
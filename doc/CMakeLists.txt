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

# Documentation 

# doc/imgs subdirectory
add_subdirectory(imgs)

# Regenerate the block diagram from its dot source when it changes (in-place),
# so the committed png never goes stale against woss_db_diagram.dot.
# Wired ONLY when BOTH dependencies are found (Python interpreter AND graphviz
# `dot`): on systems missing either one the committed png is used as-is (no
# error, no regeneration).
find_program(WOSS_DIAGRAM_PYTHON NAMES python3 python)
find_program(WOSS_DIAGRAM_DOT NAMES dot)
if(WOSS_DIAGRAM_PYTHON AND WOSS_DIAGRAM_DOT)
  add_custom_command(
    OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/imgs/woss_db_diagram.png
    COMMAND ${WOSS_DIAGRAM_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/gen_woss_db_diagram.py ${WOSS_DIAGRAM_DOT}
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/woss_db_diagram.dot
    COMMENT "Regenerating imgs/woss_db_diagram.png from woss_db_diagram.dot"
    VERBATIM)
  add_custom_target(woss-db-diagram ALL DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/imgs/woss_db_diagram.png)
else()
  set(WOSS_DIAGRAM_MISSING "")
  if(NOT WOSS_DIAGRAM_PYTHON)
    set(WOSS_DIAGRAM_MISSING "python")
  endif()
  if(NOT WOSS_DIAGRAM_DOT)
    if(WOSS_DIAGRAM_MISSING)
      set(WOSS_DIAGRAM_MISSING "${WOSS_DIAGRAM_MISSING} and graphviz(dot)")
    else()
      set(WOSS_DIAGRAM_MISSING "graphviz(dot)")
    endif()
  endif()
  message(STATUS
    "Diagram auto-regeneration disabled (missing: ${WOSS_DIAGRAM_MISSING}); "
    "woss_db_diagram.png will NOT be auto-regenerated (the committed image is used as-is; "
    "run doc/gen_woss_db_diagram.py manually on a machine with Python+graphviz)")
endif()

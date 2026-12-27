cmake_minimum_required(VERSION 3.22)
set(PROJECT_VER "2.14.0")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(mw_kc01)

# The logo lives in its own partition so it can be replaced without rebuilding.
# `idf.py flash` writes the default (Morwave) logo; use tools/flash_logo.sh for a customer.
partition_table_get_partition_info(logo_offset "--partition-name logo" "offset")
esptool_py_flash_target_image(flash logo "${logo_offset}" "${CMAKE_SOURCE_DIR}/assets/logo.bin")

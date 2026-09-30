# 用法：cmake -DSRC=<源文件> -DDST=<目标文件> -P copy_if_missing.cmake
#
# 只在目标文件不存在时复制。构建输出目录下的 options.ini / todos.ini 是用户的
# 真实数据，不能在每次构建时被默认模板覆盖。
if(NOT EXISTS "${DST}")
    # file(COPY_FILE) 需要 CMake 3.21，这里用 configure_file 以兼容 3.16
    configure_file("${SRC}" "${DST}" COPYONLY)
endif()

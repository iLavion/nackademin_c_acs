---@diagnostic disable: undefined-global

add_rules("mode.debug", "mode.release")

set_languages("c23")
set_warnings("all", "error")

target("nackademin_c_acs")
set_kind("binary")
add_includedirs("include")
add_files("src/*.c", "src/core/*.c", "src/acs/*.c", "src/platform/posix.c")
add_cflags("-fstack-usage", { force = true })
set_toolset("ld", "gcc")
add_syslinks("uuid", "cjson")

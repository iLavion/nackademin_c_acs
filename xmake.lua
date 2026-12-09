---@diagnostic disable: undefined-global

add_rules("mode.debug", "mode.release")

set_languages("c23")
set_warnings("all", "error")

target("nackademin_c_acs")
set_kind("binary")
add_files("src/*.c")
add_cflags("-fstack-usage", { force = true })
set_toolset("ld", "gcc")

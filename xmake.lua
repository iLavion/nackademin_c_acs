---@diagnostic disable: undefined-global

add_rules("mode.debug", "mode.release")

set_languages("c23")
set_warnings("all", "error")

target("nackademin_c_acs")
set_kind("binary")
add_includedirs("include")
add_files("src/*.c", "src/core/*.c", "src/acs/*.c")

if is_plat("windows") then
    add_files("src/platform/windows.c")
    add_syslinks("rpcrt4")
elseif is_plat("linux", "bsd") then
    add_files("src/platform/posix.c")
    add_syslinks("uuid")
elseif is_plat("macosx") then
    add_files("src/platform/posix.c")
end

if not is_plat("windows") then
    add_cflags("-fstack-usage", { force = true })
    set_toolset("ld", "gcc")
end

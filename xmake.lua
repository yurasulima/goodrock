set_project("goodcore")
set_languages("c++23")
set_warnings("all", "extra")
add_rules("mode.debug", "mode.release")
add_rules("plugin.compile_commands.autoupdate", {outputdir = "build"})

add_requires("asio", "libdatachannel", "openssl3", "libdeflate", "spdlog")
add_requires("catch2 3.x")

if is_plat("windows") then
    add_cxflags("/utf-8")
    add_defines("_WIN32_WINNT=0x0A00")  -- Windows 10+
end

target("goodcore")
    set_kind("static")
    add_files("src/**.cpp|Main.cpp")
    add_includedirs("src", {public = true})
    add_packages("asio", "libdatachannel", "openssl3", "libdeflate", "spdlog", {public = true})

target("server")
    set_kind("binary")
    add_files("src/Main.cpp")
    add_deps("goodcore")

target("tests")
    set_kind("binary")
    set_default(false)
    add_files("tests/**.cpp")
    add_deps("goodcore")
    add_packages("catch2")
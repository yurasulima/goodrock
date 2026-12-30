set_project("goodcore")
set_languages("c++23")
set_warnings("all", "extra")
add_rules("mode.debug", "mode.release")
add_rules("plugin.compile_commands.autoupdate", {outputdir = "build"})

add_requires("taskflow", "asio", "libdatachannel", "openssl3", "libdeflate", "spdlog")


option("profile")
    set_default(false)
    set_showmenu(true)
    set_description("Увімкнути Tracy")
option_end()


add_requires("tracy", {configs = {tracy_enable = has_config("profile"), on_demand = true}})
add_requires("catch2 3.x")
add_requires("entt")
add_requires("rocksdb v11.12")
add_requires("nlohmann_json")
add_requires("cpp-httplib", {configs = {ssl = true}})
add_requires("stb")
if is_plat("windows") then
    add_cxflags("/utf-8")
    add_defines("_WIN32_WINNT=0x0A00")  -- Windows 10+
end




option("asan")
    set_default(false)
    set_showmenu(true)
option_end()

if has_config("asan") then
    add_cxflags("/fsanitize=address", {force = true})
    add_defines("_DISABLE_STRING_ANNOTATION", "_DISABLE_VECTOR_ANNOTATION")
end


target("goodcore")
    set_kind("static")
    add_files("src/**.cpp|Main.cpp")
    add_includedirs("src", {public = true})
    add_packages("rocksdb", "nlohmann_json", "cpp-httplib", "stb")
    add_packages("entt", "taskflow", "tracy", "asio", "libdatachannel", "openssl3", "libdeflate", "spdlog", {public = true})
    add_includedirs("src", "api", {public = true})

target("server")
    set_kind("binary")
    add_files("src/Main.cpp")
    add_deps("goodcore")

target("tests")
    set_kind("binary")
    set_default(false)
    add_files("tests/*.cpp")
    add_deps("goodcore")
    add_packages("catch2", "nlohmann_json")

target("bench")
    set_kind("binary")
    set_default(false)
    add_files("bench/Main.cpp")
    add_deps("goodcore")

target("bench_ecs")
    set_kind("binary")
    set_default(false)
    add_files("bench/Ecs.cpp")
    add_deps("goodcore")

target("bench_items")
    set_kind("binary")
    set_default(false)
    add_files("bench/Items.cpp")
    add_deps("goodcore")

target("bench_dig")
    set_kind("binary")
    set_default(false)
    add_files("bench/Digging.cpp")
    add_deps("goodcore")

target("bench_chests")
    set_kind("binary")
    set_default(false)
    add_files("bench/Chests.cpp")
    add_deps("goodcore")

target("bench_furnaces")
    set_kind("binary")
    set_default(false)
    add_files("bench/Furnaces.cpp")
    add_deps("goodcore")

target("bench_water")
    set_kind("binary")
    set_default(false)
    add_files("bench/Water.cpp")
    add_deps("goodcore")

target("bench_mobs")
    set_kind("binary")
    set_default(false)
    add_files("bench/Mobs.cpp")
    add_deps("goodcore")

-- приклади модів, у кожного свій xmake.lua
includes("mods/*/xmake.lua")

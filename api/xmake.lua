-- Правило для модів: збирає DLL і кладе її в папку mods
local api = os.scriptdir()

rule("goodrock.mod")
    on_load(function (target)
        target:set("kind", "shared")
        target:set("prefixname", "")
        target:set("languages", "c++23")
        target:add("includedirs", api)
        if target:is_plat("windows") then
            target:add("cxflags", "/utf-8")
        end
        target:set("targetdir", path.join(target:targetdir(), "mods"))
    end)
rule_end()

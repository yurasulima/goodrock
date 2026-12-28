add_rules("mode.debug", "mode.release")
includes("../../api")

target("islands")
    add_rules("goodrock.mod")
    add_files("*.cpp")

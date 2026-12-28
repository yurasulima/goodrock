add_rules("mode.debug", "mode.release")
includes("../../api")

target("pictures")
    add_rules("goodrock.mod")
    add_files("*.cpp")

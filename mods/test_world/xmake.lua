add_rules("mode.debug", "mode.release")
includes("../../api")

target("test_world")
    add_rules("goodrock.mod")
    add_files("*.cpp")

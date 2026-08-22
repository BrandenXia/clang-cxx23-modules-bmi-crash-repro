add_rules("mode.release")

set_languages("c++23")
set_policy("build.c++.modules", true)

target("repro-core")
  set_kind("static")
  add_files("src/bytes.cppm", "src/result.cppm", {public = true})

target("repro-storage")
  set_kind("static")
  add_files("src/reader.cppm", {public = true})
  add_deps("repro-core")

target("repro-service")
  set_kind("static")
  add_files("src/service.cppm", "src/local.cppm", {public = true})
  add_deps("repro-core", "repro-storage")

target("repro")
  set_kind("binary")
  add_files("src/main.cpp")
  add_deps("repro-service")

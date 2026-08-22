# Clang C++23 modules BMI crash investigation

This folder contains the reduction and final report for a Clang frontend crash
observed while compiling Sakuin's aggregate service module. The candidate
source transition exported a member whose return type crosses named-module
boundaries as an alias for
`std::expected<std::vector<std::byte>, Error>`.

The four-module reduction is intentionally honest about its current status: it
does **not** reproduce the frontend crash on a clean build. It does reproduce a
separate incremental module-dependency failure with this xmake/Clang toolchain.
See [BUG_REPORT.md](BUG_REPORT.md) for the evidence, conclusions, and original
compiler-generated crash artifacts.

Run:

```sh
chmod +x reproduce.sh
./reproduce.sh
```

The script runs clean control and candidate builds, then changes the exported
interface incrementally. It uses C++23 modules, release optimization, xmake's
reduced-BMI pipeline, and serial builds to rule out parallelism.

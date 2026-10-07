cmake_minimum_required(VERSION 3.22)

project(EPHEMERIS VERSION 0.1.0)

# ---------------------------------------------------------------------------
# EPHEMERIS monorepo
#   engine/  — generative core, pure C++17, zero dependencies.
#              This is the code that will also run on embedded hardware.
#   plugin/  — JUCE wrapper producing AU / VST3 / Standalone.
#   firmware/ (future) — embedded target linking engine/.
# ---------------------------------------------------------------------------

add_subdirectory(JUCE)
add_subdirectory(engine)
add_subdirectory(plugin)

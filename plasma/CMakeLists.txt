cmake_minimum_required(VERSION 3.20)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(SiftworksPlasma LANGUAGES CXX)
    enable_testing()
endif()
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
add_library(siftworks-plasma-model STATIC model/lab.cpp)
target_include_directories(siftworks-plasma-model PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(siftworks-plasma-model PUBLIC cxx_std_20)
add_executable(siftworks-plasma-check host/witness.cpp)
target_link_libraries(siftworks-plasma-check PRIVATE siftworks-plasma-model)
add_test(NAME siftworks-plasma-model COMMAND siftworks-plasma-check)
add_subdirectory(processes)
# Engine-owned integration: all mode laws still live in the process lane.
target_sources(siftworks-plasma-processes PRIVATE processes/ppde.cpp examples/sic_fixture.cpp)
add_executable(siftworks-plasma-stage-c-check processes/tests/stage_c_witness.cpp)
target_link_libraries(siftworks-plasma-stage-c-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-stage-c COMMAND siftworks-plasma-stage-c-check)
set_tests_properties(siftworks-plasma-stage-c PROPERTIES PASS_REGULAR_EXPRESSION "Canonical damage-aware comparisons executed." FAIL_REGULAR_EXPRESSION "BLOCKED:")
add_executable(siftworks-plasma-resume-check qa/session_resume.cpp)
target_link_libraries(siftworks-plasma-resume-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-session-resume COMMAND siftworks-plasma-resume-check)
add_executable(siftworks-plasma-damage-check host/damage_session_witness.cpp)
target_link_libraries(siftworks-plasma-damage-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-damage-session COMMAND siftworks-plasma-damage-check)
add_executable(siftworks-plasma-sequential-check qa/sequential_access.cpp)
target_link_libraries(siftworks-plasma-sequential-check PRIVATE siftworks-plasma-model)
add_test(NAME siftworks-plasma-sequential-access COMMAND siftworks-plasma-sequential-check)
add_executable(siftworks-plasma-session-check host/session_witness.cpp)
target_link_libraries(siftworks-plasma-session-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-session COMMAND siftworks-plasma-session-check)
add_executable(siftworks-plasma-cross-stage qa/cross_stage.cpp)
target_link_libraries(siftworks-plasma-cross-stage PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-cross-stage COMMAND siftworks-plasma-cross-stage)
add_executable(siftworks-plasma-deep-session-check host/deep_session_witness.cpp)
target_link_libraries(siftworks-plasma-deep-session-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-deep-session COMMAND siftworks-plasma-deep-session-check)
if(WIN32)
    add_executable(siftworks-plasma WIN32 app/windows.cpp)
    target_compile_definitions(siftworks-plasma PRIVATE UNICODE _UNICODE)
    target_link_libraries(siftworks-plasma PRIVATE siftworks-plasma-processes user32 gdi32 comdlg32)
    if(MINGW)
        target_link_options(siftworks-plasma PRIVATE -municode)
    endif()
    add_executable(siftworks-plasma-console app/console.cpp)
    target_link_libraries(siftworks-plasma-console PRIVATE siftworks-plasma-processes)
else()
    add_executable(siftworks-plasma app/console.cpp)
    target_link_libraries(siftworks-plasma PRIVATE siftworks-plasma-processes)
endif()
add_executable(siftworks-plasma-stage-e-boundary-check qa/stage_e_boundary.cpp)
target_link_libraries(siftworks-plasma-stage-e-boundary-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-stage-e-boundary COMMAND siftworks-plasma-stage-e-boundary-check)
add_executable(siftworks-plasma-deposition-session-check host/deposition_session_witness.cpp)
target_link_libraries(siftworks-plasma-deposition-session-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-deposition-session COMMAND siftworks-plasma-deposition-session-check)

add_executable(siftworks-plasma-surface-nano-qa qa/surface_nano_competition.cpp)
target_link_libraries(siftworks-plasma-surface-nano-qa PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-surface-nano-competition COMMAND siftworks-plasma-surface-nano-qa)


add_executable(siftworks-plasma-nano-session-check host/nano_session_witness.cpp)
target_link_libraries(siftworks-plasma-nano-session-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-nano-session COMMAND siftworks-plasma-nano-session-check)

add_executable(siftworks-plasma-beam-sparse-qa qa/beam_sparse_donor.cpp)
target_link_libraries(siftworks-plasma-beam-sparse-qa PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-beam-sparse-qa COMMAND siftworks-plasma-beam-sparse-qa)

add_executable(siftworks-plasma-beam-session-check host/beam_session_witness.cpp)
target_link_libraries(siftworks-plasma-beam-session-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-beam-session COMMAND siftworks-plasma-beam-session-check)

# Stage H field integration and separately authored independent QA.
add_executable(siftworks-plasma-stage-h-field-qa qa/stage_h_field_qa.cpp)
target_link_libraries(siftworks-plasma-stage-h-field-qa PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-stage-h-field-qa COMMAND siftworks-plasma-stage-h-field-qa)
add_executable(siftworks-plasma-field-session-check host/field_session_witness.cpp)
target_link_libraries(siftworks-plasma-field-session-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-field-session COMMAND siftworks-plasma-field-session-check)

add_executable(siftworks-plasma-workflow-qa qa/workflow_readout_qa.cpp)
target_link_libraries(siftworks-plasma-workflow-qa PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-workflow-qa COMMAND siftworks-plasma-workflow-qa)
add_executable(siftworks-plasma-workflow-session host/workflow_session_witness.cpp)
target_link_libraries(siftworks-plasma-workflow-session PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-workflow-session COMMAND siftworks-plasma-workflow-session)

# Independent regional boundary QA and engine presentation/report witnesses.
add_executable(siftworks-plasma-workflow-boundaries-qa qa/workflow_boundaries_qa.cpp)
target_link_libraries(siftworks-plasma-workflow-boundaries-qa PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-workflow-boundaries COMMAND siftworks-plasma-workflow-boundaries-qa)
add_executable(siftworks-plasma-workflow-report-check host/workflow_report_witness.cpp)
target_link_libraries(siftworks-plasma-workflow-report-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-workflow-report COMMAND siftworks-plasma-workflow-report-check)


# Shared app policy for explicit layout selection and read-only diagnostics.
add_executable(siftworks-plasma-region-ui-check host/region_layout_ui_witness.cpp)
target_link_libraries(siftworks-plasma-region-ui-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-region-ui COMMAND siftworks-plasma-region-ui-check)

add_executable(siftworks-plasma-card-ui-check host/experiment_card_ui_witness.cpp)
target_link_libraries(siftworks-plasma-card-ui-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-card-ui COMMAND siftworks-plasma-card-ui-check)

# Shared display policy: coating-only observation, no session writes.
add_executable(siftworks-plasma-coating-ui-check host/coating_observation_ui_witness.cpp)
target_link_libraries(siftworks-plasma-coating-ui-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-coating-ui COMMAND siftworks-plasma-coating-ui-check)

# App presentation for bounded, read-only committed virtual activity history.
add_executable(siftworks-plasma-activity-ui-check host/activity_chronicle_ui_witness.cpp)
target_link_libraries(siftworks-plasma-activity-ui-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-activity-ui COMMAND siftworks-plasma-activity-ui-check)

# Authored two-stage virtual sequence uses the same canonical Session.
add_executable(siftworks-plasma-sequence-check host/sequence_session_witness.cpp)
target_link_libraries(siftworks-plasma-sequence-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-sequence-session COMMAND siftworks-plasma-sequence-check)

add_executable(siftworks-plasma-sequence-passport-check host/sequence_passport_witness.cpp)
target_link_libraries(siftworks-plasma-sequence-passport-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-sequence-passport COMMAND siftworks-plasma-sequence-passport-check)

# Authoring editor uses canonical Session; independent boundary witness is
# separately owned by QA and registered here alongside the editor checks.
add_executable(siftworks-plasma-authoring-check host/virtual_authoring_witness.cpp)
target_link_libraries(siftworks-plasma-authoring-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-authoring COMMAND siftworks-plasma-authoring-check)
add_executable(siftworks-plasma-sequence-finite-stock-qa qa/sequence_finite_stock_qa.cpp)
target_link_libraries(siftworks-plasma-sequence-finite-stock-qa PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-sequence-finite-stock COMMAND siftworks-plasma-sequence-finite-stock-qa)

# Display-only canonical readout caching: compare exact independent calculations
# and persisted bytes across edits; the test reports only host readout timings.
add_executable(siftworks-plasma-readout-cache-check host/readout_cache_witness.cpp)
target_link_libraries(siftworks-plasma-readout-cache-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-readout-cache COMMAND siftworks-plasma-readout-cache-check)

# Compact native chamber card scrolling uses the shared geometry contract.
add_executable(siftworks-plasma-chamber-viewport-check host/chamber_viewport_witness.cpp)
target_link_libraries(siftworks-plasma-chamber-viewport-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-chamber-viewport COMMAND siftworks-plasma-chamber-viewport-check)

# Engine-owned read-only picture overlay and revision-scoped selection witness.
add_executable(siftworks-plasma-film-inspection-check host/film_patch_inspection_witness.cpp)
target_link_libraries(siftworks-plasma-film-inspection-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-film-inspection COMMAND siftworks-plasma-film-inspection-check)

# Engine-owned explicit paired virtual picture inspection and coordinate witness.
add_executable(siftworks-plasma-paired-inspection-check host/paired_picture_inspection_witness.cpp)
target_link_libraries(siftworks-plasma-paired-inspection-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-paired-inspection COMMAND siftworks-plasma-paired-inspection-check)

add_executable(siftworks-plasma-fresh-picture-authoring-check host/fresh_picture_authoring_witness.cpp)
target_link_libraries(siftworks-plasma-fresh-picture-authoring-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-fresh-picture-authoring COMMAND siftworks-plasma-fresh-picture-authoring-check)

# Independent fixed-seed palette-drawing differential and transaction QA.
add_executable(siftworks-plasma-mixed-picture-oracle-qa qa/mixed_picture_oracle_qa.cpp)
target_link_libraries(siftworks-plasma-mixed-picture-oracle-qa PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-mixed-picture-oracle COMMAND siftworks-plasma-mixed-picture-oracle-qa)

# Independent integration between imported palette geometry and edge readout.
add_executable(siftworks-plasma-clipboard-edge-qa qa/clipboard_edge_integration_qa.cpp)
target_link_libraries(siftworks-plasma-clipboard-edge-qa PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-clipboard-edge COMMAND siftworks-plasma-clipboard-edge-qa)


# Shared read-only canonical ordered picture pair presentation.
add_executable(siftworks-plasma-picture-edge-ui-check host/picture_edge_ui_witness.cpp)
target_link_libraries(siftworks-plasma-picture-edge-ui-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-picture-edge-ui COMMAND siftworks-plasma-picture-edge-ui-check)

# Actual portable console workflow; no Python dependency for the application.
find_package(Python3 3.9 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
    if(WIN32)
        set(picture_changes_console_target siftworks-plasma-console)
    else()
        set(picture_changes_console_target siftworks-plasma)
    endif()
    add_test(NAME siftworks-plasma-picture-changes-console
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/host/picture_changes_console_witness.py"
            "$<TARGET_FILE:${picture_changes_console_target}>")
    add_test(NAME siftworks-plasma-picture-motif-origin-console
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/host/picture_motif_origin_console_witness.py"
            "$<TARGET_FILE:${picture_changes_console_target}>")
    add_test(NAME siftworks-plasma-picture-wrap-console
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/host/picture_wrap_console_witness.py"
            "$<TARGET_FILE:${picture_changes_console_target}>")
    add_test(NAME siftworks-plasma-picture-motif-console
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/host/picture_motif_console_witness.py"
            "$<TARGET_FILE:${picture_changes_console_target}>")
endif()

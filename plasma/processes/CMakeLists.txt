# SPDX-License-Identifier: GPL-3.0-only
cmake_minimum_required(VERSION 3.20)
# Supports both independent Process Lane CPU proof and inclusion in the shared
# plasma CMake tree. Always consumes the same model implementation.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(SiftworksEtchProcesses LANGUAGES CXX)
    enable_testing()
endif()
if(NOT TARGET siftworks-plasma-model)
    add_library(siftworks-plasma-model STATIC ../model/lab.cpp)
    target_include_directories(siftworks-plasma-model PUBLIC "..")
    target_compile_features(siftworks-plasma-model PUBLIC cxx_std_20)
endif()
add_library(siftworks-plasma-processes STATIC etch_modes.cpp ../examples/mesa_fixture.cpp)
target_link_libraries(siftworks-plasma-processes PUBLIC siftworks-plasma-model)
target_compile_features(siftworks-plasma-processes PUBLIC cxx_std_20)
add_executable(siftworks-plasma-stage-b-check tests/stage_b_witness.cpp)
target_link_libraries(siftworks-plasma-stage-b-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-stage-b COMMAND siftworks-plasma-stage-b-check)

# Stage D process-lane toy cyclic etch demonstration using the canonical Lab.
target_sources(siftworks-plasma-processes PRIVATE drie.cpp ../examples/silicon_trench.cpp)
add_executable(siftworks-plasma-stage-d-check tests/stage_d_witness.cpp)
target_link_libraries(siftworks-plasma-stage-d-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-stage-d COMMAND siftworks-plasma-stage-d-check)
set_tests_properties(siftworks-plasma-stage-d PROPERTIES PASS_REGULAR_EXPRESSION "Stage D canonical cyclic material and matched controls executed." FAIL_REGULAR_EXPRESSION "FAIL:")
# Stage E continuous deposition plus pre-integration surface-cycle reference.
target_sources(siftworks-plasma-processes PRIVATE deposition.cpp ../examples/coating_fixture.cpp)
add_executable(siftworks-plasma-stage-e-check tests/stage_e_witness.cpp)
target_link_libraries(siftworks-plasma-stage-e-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-stage-e COMMAND siftworks-plasma-stage-e-check)
set_tests_properties(siftworks-plasma-stage-e PROPERTIES PASS_REGULAR_EXPRESSION "native qualitative continuous films and staged saturation witness PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Stage F independent patterned growth reference.
target_sources(siftworks-plasma-processes PRIVATE nanogrowth.cpp ../examples/nanogrowth_fixture.cpp)
add_executable(siftworks-plasma-stage-f-check tests/stage_f_witness.cpp)
target_link_libraries(siftworks-plasma-stage-f-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-stage-f COMMAND siftworks-plasma-stage-f-check)
set_tests_properties(siftworks-plasma-stage-f PROPERTIES PASS_REGULAR_EXPRESSION "Stage F patterned growth witness PASS" FAIL_REGULAR_EXPRESSION "FAIL:")
# Stage G independent beam geometry and separate donor exchange.
target_sources(siftworks-plasma-processes PRIVATE beam_exchange.cpp ../examples/beam_fixture.cpp)
add_executable(siftworks-plasma-stage-g-check tests/stage_g_witness.cpp)
target_link_libraries(siftworks-plasma-stage-g-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-stage-g COMMAND siftworks-plasma-stage-g-check)
set_tests_properties(siftworks-plasma-stage-g PROPERTIES PASS_REGULAR_EXPRESSION "Stage G beam exchange witness PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Stage H independent unitless chamber field reference.
target_sources(siftworks-plasma-processes PRIVATE chamber_field.cpp)
add_executable(siftworks-plasma-stage-h-field-check tests/stage_h_field_witness.cpp)
target_link_libraries(siftworks-plasma-stage-h-field-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-stage-h-field COMMAND siftworks-plasma-stage-h-field-check)
set_tests_properties(siftworks-plasma-stage-h-field PROPERTIES PASS_REGULAR_EXPRESSION "Stage H toy field witness PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Stage H/I fixed-checkpoint feature and interface readout.
target_sources(siftworks-plasma-processes PRIVATE workflow_readout.cpp)
add_executable(siftworks-plasma-workflow-check tests/workflow_readout_witness.cpp)
target_link_libraries(siftworks-plasma-workflow-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-workflow COMMAND siftworks-plasma-workflow-check)
set_tests_properties(siftworks-plasma-workflow PROPERTIES PASS_REGULAR_EXPRESSION "Stage H/I workflow readout PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Actual preparation -> coating checkpoints and residual severity census.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    target_sources(siftworks-plasma-processes PRIVATE ppde.cpp ../examples/sic_fixture.cpp)
endif()
add_executable(siftworks-plasma-sic-workflow-check tests/sic_workflow_witness.cpp)
target_link_libraries(siftworks-plasma-sic-workflow-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-sic-workflow COMMAND siftworks-plasma-sic-workflow-check)
set_tests_properties(siftworks-plasma-sic-workflow PROPERTIES PASS_REGULAR_EXPRESSION "SiC preparation coating workflow PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Geometry-only editable region layout suggestions for compound checkpoints.
target_sources(siftworks-plasma-processes PRIVATE workflow_layouts.cpp)
add_executable(siftworks-plasma-layout-check tests/workflow_layouts_witness.cpp)
target_link_libraries(siftworks-plasma-layout-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-workflow-layout COMMAND siftworks-plasma-layout-check)
set_tests_properties(siftworks-plasma-workflow-layout PROPERTIES PASS_REGULAR_EXPRESSION "Reference layout witness PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Read-only staged virtual experiments against the canonical Session.
add_executable(siftworks-plasma-experiment-template-check tests/workflow_experiments_witness.cpp)
target_link_libraries(siftworks-plasma-experiment-template-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-experiment-template COMMAND siftworks-plasma-experiment-template-check)
set_tests_properties(siftworks-plasma-experiment-template PROPERTIES PASS_REGULAR_EXPRESSION "Virtual experiment templates PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Coating-only history, actual phase and independent reference-access contrasts.
add_executable(siftworks-plasma-coating-observation-check tests/coating_experiment_witness.cpp)
target_link_libraries(siftworks-plasma-coating-observation-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-coating-observation COMMAND siftworks-plasma-coating-observation-check)
set_tests_properties(siftworks-plasma-coating-observation PROPERTIES PASS_REGULAR_EXPRESSION "Virtual coating observation PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Read-only committed event chronology; selection and pending phases stay separate.
add_executable(siftworks-plasma-activity-chronicle-check tests/activity_chronicle_witness.cpp)
target_link_libraries(siftworks-plasma-activity-chronicle-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-activity-chronicle COMMAND siftworks-plasma-activity-chronicle-check)
set_tests_properties(siftworks-plasma-activity-chronicle PROPERTIES PASS_REGULAR_EXPRESSION "Virtual activity chronicle PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Independent saved endpoints, actual material agreement and shared virtual windows.
add_executable(siftworks-plasma-endpoint-compare-check tests/experiment_compare_witness.cpp)
target_link_libraries(siftworks-plasma-endpoint-compare-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-endpoint-compare COMMAND siftworks-plasma-endpoint-compare-check)
set_tests_properties(siftworks-plasma-endpoint-compare PROPERTIES PASS_REGULAR_EXPRESSION "Virtual endpoint comparison PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Geometry-only fictional grid topology readout, independent of mode selection.
add_executable(siftworks-plasma-grid-void-check tests/grid_void_witness.cpp)
target_link_libraries(siftworks-plasma-grid-void-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-grid-void COMMAND siftworks-plasma-grid-void-check)
set_tests_properties(siftworks-plasma-grid-void PROPERTIES PASS_REGULAR_EXPRESSION "Virtual grid void census PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Editable fictional layer gallery and actual canonical sequence checkpoints.
add_executable(siftworks-plasma-layer-gallery-check tests/layer_gallery_witness.cpp)
target_link_libraries(siftworks-plasma-layer-gallery-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-layer-gallery COMMAND siftworks-plasma-layer-gallery-check)
set_tests_properties(siftworks-plasma-layer-gallery PROPERTIES PASS_REGULAR_EXPRESSION "Virtual layer gallery PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Authored gallery geometry recognition, persisted cards and actual access contrasts.
add_executable(siftworks-plasma-gallery-cards-check tests/layer_gallery_cards_witness.cpp)
target_link_libraries(siftworks-plasma-gallery-cards-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-gallery-cards COMMAND siftworks-plasma-gallery-cards-check)
set_tests_properties(siftworks-plasma-gallery-cards PROPERTIES PASS_REGULAR_EXPRESSION "Virtual authored gallery observation PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Read-only virtual picture segmentation; IDs are snapshot-local, not material history.
add_executable(siftworks-plasma-film-patch-check tests/film_patch_witness.cpp)
target_link_libraries(siftworks-plasma-film-patch-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-film-patch COMMAND siftworks-plasma-film-patch-check)
set_tests_properties(siftworks-plasma-film-patch PROPERTIES PASS_REGULAR_EXPRESSION "Virtual film patch picture PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Purely visual paired repeated-motif comparison, committed reference/current grid.
add_executable(siftworks-plasma-paired-picture-check tests/paired_picture_witness.cpp)
target_link_libraries(siftworks-plasma-paired-picture-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-paired-picture COMMAND siftworks-plasma-paired-picture-check)
set_tests_properties(siftworks-plasma-paired-picture PROPERTIES PASS_REGULAR_EXPRESSION "Virtual paired picture PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Fresh fictional colour-picture stencil authoring; no runtime law or live edit.
add_executable(siftworks-plasma-fresh-picture-check tests/fresh_picture_stencil_witness.cpp)
target_link_libraries(siftworks-plasma-fresh-picture-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-fresh-picture COMMAND siftworks-plasma-fresh-picture-check)
set_tests_properties(siftworks-plasma-fresh-picture PROPERTIES PASS_REGULAR_EXPRESSION "Virtual fresh picture stencil PASS" FAIL_REGULAR_EXPRESSION "FAIL:")
# Read-only fictional palette edit observation, not Session or process history.
add_executable(siftworks-plasma-picture-edit-observation-check tests/picture_edit_observation_witness.cpp)
target_link_libraries(siftworks-plasma-picture-edit-observation-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-picture-edit-observation COMMAND siftworks-plasma-picture-edit-observation-check)
set_tests_properties(siftworks-plasma-picture-edit-observation PROPERTIES PASS_REGULAR_EXPRESSION "Fictional picture edit observation: [0-9]+ checks passed" FAIL_REGULAR_EXPRESSION "FAIL:")

# Fresh fictional picture motif clipboard; no live Session edit.
add_executable(siftworks-plasma-fresh-motif-check tests/fresh_picture_motif_witness.cpp)
target_link_libraries(siftworks-plasma-fresh-motif-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-fresh-motif COMMAND siftworks-plasma-fresh-motif-check)
set_tests_properties(siftworks-plasma-fresh-motif PROPERTIES PASS_REGULAR_EXPRESSION "Virtual fresh picture motif PASS" FAIL_REGULAR_EXPRESSION "FAIL:")
# Fresh fictional picture bucket with explicit selection-boundary refusal.
add_executable(siftworks-plasma-fresh-bucket-check tests/fresh_picture_bucket_witness.cpp)
target_link_libraries(siftworks-plasma-fresh-bucket-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-fresh-bucket COMMAND siftworks-plasma-fresh-bucket-check)
set_tests_properties(siftworks-plasma-fresh-bucket PROPERTIES PASS_REGULAR_EXPRESSION "Virtual fresh picture bucket PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Portable fictional palette-picture clipboard; independent fresh drawing only.
add_executable(siftworks-plasma-picture-clipboard-check tests/picture_clipboard_witness.cpp)
target_link_libraries(siftworks-plasma-picture-clipboard-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-picture-clipboard COMMAND siftworks-plasma-picture-clipboard-check)
set_tests_properties(siftworks-plasma-picture-clipboard PROPERTIES PASS_REGULAR_EXPRESSION "Virtual picture clipboard PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Picture edge pair census; read-only canonical geometry, no process interpretation.
add_executable(siftworks-plasma-picture-edge-check tests/picture_edge_witness.cpp)
target_link_libraries(siftworks-plasma-picture-edge-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-picture-edge COMMAND siftworks-plasma-picture-edge-check)
set_tests_properties(siftworks-plasma-picture-edge PROPERTIES PASS_REGULAR_EXPRESSION "Virtual picture edge census PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Exact, read-only fictional colour-change overlay using deterministic rectangular runs.
add_executable(siftworks-plasma-picture-change-check tests/picture_change_rectangles_witness.cpp)
target_link_libraries(siftworks-plasma-picture-change-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-picture-change COMMAND siftworks-plasma-picture-change-check)
set_tests_properties(siftworks-plasma-picture-change PROPERTIES PASS_REGULAR_EXPRESSION "Virtual picture change rectangles PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Connected net colour-change components; exact snapshot grouping, not history.
add_executable(siftworks-plasma-picture-change-components-check tests/picture_change_components_witness.cpp)
target_link_libraries(siftworks-plasma-picture-change-components-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-picture-change-components COMMAND siftworks-plasma-picture-change-components-check)
set_tests_properties(siftworks-plasma-picture-change-components PROPERTIES PASS_REGULAR_EXPRESSION "Virtual picture change components PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Independent mixed-colour DSU oracle, reversal and maximum legal picture extent.
add_executable(siftworks-plasma-picture-component-qa-check tests/picture_component_qa.cpp)
target_link_libraries(siftworks-plasma-picture-component-qa-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-picture-component-qa COMMAND siftworks-plasma-picture-component-qa-check)
set_tests_properties(siftworks-plasma-picture-component-qa PROPERTIES PASS_REGULAR_EXPRESSION "Independent virtual connected-picture topology PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Explicit three-checkpoint fictional palette recurrence, not process history.
add_executable(siftworks-plasma-picture-triptych-check tests/picture_triptych_witness.cpp)
target_link_libraries(siftworks-plasma-picture-triptych-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-picture-triptych COMMAND siftworks-plasma-picture-triptych-check)
set_tests_properties(siftworks-plasma-picture-triptych PROPERTIES PASS_REGULAR_EXPRESSION "Virtual picture triptych PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Three committed virtual pictures: coordinate access and closure census.
add_executable(siftworks-plasma-workflow-void-access-check tests/workflow_void_access_witness.cpp)
target_link_libraries(siftworks-plasma-workflow-void-access-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-workflow-void-access COMMAND siftworks-plasma-workflow-void-access-check)
set_tests_properties(siftworks-plasma-workflow-void-access PROPERTIES PASS_REGULAR_EXPRESSION "Virtual workflow void access PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Exact coordinate links between two explicit fictional Film-colour snapshots.
add_executable(siftworks-plasma-film-overlap-check tests/film_patch_overlap_witness.cpp)
target_link_libraries(siftworks-plasma-film-overlap-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-film-overlap COMMAND siftworks-plasma-film-overlap-check)
set_tests_properties(siftworks-plasma-film-overlap PROPERTIES PASS_REGULAR_EXPRESSION "Virtual film patch overlap PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Exact read-only vertical toy palette stack trace, selected absolute row bounds.
add_executable(siftworks-plasma-picture-column-check tests/picture_column_trace_witness.cpp)
target_link_libraries(siftworks-plasma-picture-column-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-picture-column COMMAND siftworks-plasma-picture-column-check)
set_tests_properties(siftworks-plasma-picture-column PROPERTIES PASS_REGULAR_EXPRESSION "Virtual picture column trace PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Exact finite fictional palette motif search over explicit drawing bounds.
add_executable(siftworks-plasma-picture-motif-search-check tests/picture_motif_search_witness.cpp)
target_link_libraries(siftworks-plasma-picture-motif-search-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-picture-motif-search COMMAND siftworks-plasma-picture-motif-search-check)
set_tests_properties(siftworks-plasma-picture-motif-search PROPERTIES PASS_REGULAR_EXPRESSION "Virtual picture motif search PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Reframe fresh fictional palette canvas; explicit occupied crop protection.
add_executable(siftworks-plasma-fresh-picture-canvas-check tests/fresh_picture_canvas_witness.cpp)
target_link_libraries(siftworks-plasma-fresh-picture-canvas-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-fresh-picture-canvas COMMAND siftworks-plasma-fresh-picture-canvas-check)
set_tests_properties(siftworks-plasma-fresh-picture-canvas PROPERTIES PASS_REGULAR_EXPRESSION "Virtual fresh picture canvas PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Simultaneous fictional palette recolouring; reviewed fresh reference only.
add_executable(siftworks-plasma-fresh-palette-check tests/fresh_palette_remap_witness.cpp)
target_link_libraries(siftworks-plasma-fresh-palette-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-fresh-palette COMMAND siftworks-plasma-fresh-palette-check)
set_tests_properties(siftworks-plasma-fresh-palette PROPERTIES PASS_REGULAR_EXPRESSION "Virtual palette remap PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

# Exchange two disjoint equal-size patches in a fictional palette picture.
add_executable(siftworks-plasma-fresh-picture-exchange-check tests/fresh_picture_exchange_witness.cpp)
target_link_libraries(siftworks-plasma-fresh-picture-exchange-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-fresh-picture-exchange COMMAND siftworks-plasma-fresh-picture-exchange-check)
set_tests_properties(siftworks-plasma-fresh-picture-exchange PROPERTIES PASS_REGULAR_EXPRESSION "Fictional picture exchange PASS" FAIL_REGULAR_EXPRESSION "FAIL:")


# Fictional selected rectangle cyclic picture shift, with no process changes.
add_executable(siftworks-plasma-picture-wrap-check tests/fresh_picture_wrap_witness.cpp)
target_link_libraries(siftworks-plasma-picture-wrap-check PRIVATE siftworks-plasma-processes)
add_test(NAME siftworks-plasma-picture-wrap COMMAND siftworks-plasma-picture-wrap-check)
set_tests_properties(siftworks-plasma-picture-wrap PROPERTIES PASS_REGULAR_EXPRESSION "Fictional picture wrapping PASS" FAIL_REGULAR_EXPRESSION "FAIL:")

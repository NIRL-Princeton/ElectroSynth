# 3.24.1 is bundled in Visual Studio 2022 v17.4
# 3.24.1 is also bundled in CLion as of 2023
cmake_minimum_required(VERSION 3.25)
set(JSON_BuildTests OFF CACHE INTERNAL "")

# This tells cmake we have goodies in the /cmake folder
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include (PamplejuceVersion)
include(CPM)
# Configures universal binaries and decides which version of macOS to support
include(PamplejuceMacOS)

# Couple tweaks that IMO should be JUCE defaults
include(JUCEDefaults)
add_compile_options(-w)
# Change me!
# This is the internal name of the project and the name of JUCE's shared code target
# Note: This cannot have spaces (it may be 2024, but you can't have it all!)
# Worry not, JUCE's PRODUCT_NAME can have spaces (and is what DAWs display)
set(PROJECT_NAME "ElectorSynth")

# Worry not, JUCE's PRODUCT_NAME can have spaces (and is what DAWs will display)
# You can also just have it be the same thing as PROJECT_NAME
# You may want to append the major version on the end of this (and PROJECT_NAME) ala:
#   set(PROJECT_NAME "MyPlugin_v${MAJOR_VERSION}")
# Doing so enables major versions to show up in IDEs and DAWs as separate plugins
# allowing you to change parameters and behavior without breaking existing user projects
set(PRODUCT_NAME "ElectroSynth")

# Change me! Used for the MacOS bundle name and Installers
set(COMPANY_NAME "snyderphones")

# Change me! Used for the MacOS bundle identifier (and signing)
set(BUNDLE_ID "com.snyderphonics.electorsynth")

# Change me! Set the plugin formats you want built
# Valid choices: AAX Unity VST VST3 AU AUv3 Standalone
set(FORMATS Standalone AU VST3 AUv3)

# For simplicity, the name of the CMake project is also the name of the target
project(${PROJECT_NAME} VERSION ${CURRENT_VERSION})

# JUCE is setup as a submodule in the /JUCE folder
# Locally, you must run `git submodule update --init --recursive` once
# and later `git submodule update --remote --merge` to keep it up to date
# On Github Actions, this is done as a part of actions/checkout
add_subdirectory(JUCE)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# Add any other modules you want modules here, before the juce_add_plugin call
# juce_add_module(modules/my_module)
message("-- Adding juce modules")
juce_add_module(modules/melatonin_audio_sparklines)
message("-- Adding external libraries" )
# This adds the melatonin inspector module
add_subdirectory (modules/melatonin_inspector)
add_subdirectory(third_party/chowdsp_utils)
option(MODULE_ENABLE_TESTS "Enable tests modules" OFF)
add_subdirectory(third_party/leaf_modules)
# See `docs/CMake API.md` in the JUCE repo for all config options
juce_add_plugin("${PROJECT_NAME}"
    # Icons for the standalone app
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/packaging/icon.png"

    # Change me!
    COMPANY_NAME "${COMPANY_NAME}"
    BUNDLE_ID "${BUNDLE_ID}"

    # On MacOS, plugin is copied to ~/Users/yourname/Library/Audio/Plug-Ins/
    COPY_PLUGIN_AFTER_BUILD TRUE


        # Jeff prescribed changes
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT TRUE

        IS_SYNTH TRUE

    # Change me!
    # A four-character plugin id
    # First character MUST be uppercase for AU formats
    PLUGIN_MANUFACTURER_CODE Pamp

    # Change me!
    # A unique four-character plugin id
    # Note: this must have at least one upper-case character
    PLUGIN_CODE P001
    FORMATS "${FORMATS}"

    # The name of your final executable
    # This is how it's listed in the DAW
    # This can be different from PROJECT_NAME and can have spaces!
    # You might want to use v${MAJOR_VERSION} here once you go to v2...
    PRODUCT_NAME "${PRODUCT_NAME}")

# This lets us use our code in both the JUCE targets and our Test target
# Without running into ODR violations
add_library(SharedCode INTERFACE
        source/synthesis/framework/Processors/SoftClipModuleProcessor.cpp
        source/synthesis/framework/Processors/SoftClipModuleProcessor.h
        source/synthesis/framework/Processors/CompressorAModuleProcessor.cpp
        source/synthesis/framework/Processors/CompressorAModuleProcessor.h
        source/synthesis/framework/Processors/CompressorBModuleProcessor.cpp
        source/synthesis/framework/Processors/CompressorBModuleProcessor.h
        source/synthesis/framework/Processors/TubeDistortionModuleProcessor.cpp
        source/synthesis/framework/Processors/TubeDistortionModuleProcessor.h
        source/synthesis/framework/Processors/TubeDistortion2ModuleProcessor.cpp
        source/synthesis/framework/Processors/TubeDistortion2ModuleProcessor.h
        source/synthesis/framework/Processors/WavefolderModuleProcessor.cpp
        source/synthesis/framework/Processors/WavefolderModuleProcessor.h
        source/synthesis/framework/Processors/NonlinearShaperModuleProcessor.cpp
        source/synthesis/framework/Processors/NonlinearShaperModuleProcessor.h
        source/common/Node.h
        source/synthesis/framework/Processors/NoiseModuleProcessor.cpp
        source/synthesis/framework/Processors/NoiseModuleProcessor.h
        source/synthesis/framework/Modulators/SimpleNoiseModuleProcessor.cpp
        source/synthesis/framework/Modulators/SimpleNoiseModuleProcessor.h
        source/synthesis/framework/Modulators/PerlinNoiseModuleProcessor.cpp
        source/synthesis/framework/Modulators/PerlinNoiseModuleProcessor.h
        source/synthesis/framework/Processors/SineModuleProcessor.cpp
        source/synthesis/framework/Processors/SineModuleProcessor.h
        source/synthesis/framework/Modulators/SampleAndHoldProcessor.cpp
        source/synthesis/framework/Modulators/SampleAndHoldProcessor.h
        source/synthesis/framework/Modulators/SimpleEnvModuleProcessor.cpp
        source/synthesis/framework/Modulators/SimpleEnvModuleProcessor.h
        source/synthesis/framework/Modulators/ADEnvModuleProcessor.h
        source/synthesis/framework/Modulators/ADEnvModuleProcessor.cpp
        source/interface/components/endpoint_arrow_component.h
        source/interface/components/endpoint_arrow_component.cpp
        source/interface/components/connection_slots.cpp
        source/interface/components/connection_slots.h
        source/common/ConnectionRecord.h
        source/common/ModuleBase.h
        source/synthesis/synth_engine/ModuleGraph.cpp
        source/synthesis/synth_engine/ModuleGraph.h
        source/synthesis/framework/Modulators/ControlModuleProcessor.cpp
        source/synthesis/framework/Modulators/ControlModuleProcessor.h
        source/smexoscope/Smexoscope.cpp
        source/smexoscope/Smexoscope.h
        source/smexoscope/smex_defines.h
        source/synthesis/framework/Processors/WestCoastOscModuleProcessor.cpp
        source/synthesis/framework/Processors/WestCoastOscModuleProcessor.h
        source/synthesis/framework/Processors/WestCoast2ModuleProcessor.cpp
        source/synthesis/framework/Processors/WestCoast2ModuleProcessor.h


)

# Enable fast math, C++20 and a few other target defaults
include(SharedCodeDefaults)

# Manually list all .h and .cpp files for the plugin
# If you are like me, you'll use globs for your sanity.
# Just ensure you employ CONFIGURE_DEPENDS so the build system picks up changes
# If you want to appease the CMake gods and avoid globs, manually add files like so:
# set(SourceFiles Source/PluginEditor.h Source/PluginProcessor.h Source/PluginEditor.cpp Source/PluginProcessor.cpp)
file(GLOB_RECURSE SourceFiles CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/source/*.h")
target_sources(SharedCode INTERFACE
        ${SourceFiles}
)

# Adds a BinaryData target for embedding assets into the binary
include(Assets)

# MacOS only: Cleans up folder and target organization on Xcode.
include(XcodePrettify)
target_include_directories(SharedCode
        INTERFACE
        source/common
        source/synthesis/synth_engine
        source/synthesis
        source/synthesis/framework
        source/synthesis/framework/Processors
        source/synthesis/framework/ParamHolders
        source/synthesis/framework/Synthesiser
        #interface includes
        source/interface
        source/interface/components


        source/interface/components/opengl
        source/interface/sections

        source/interface/ParameterView
        source/interface/look_and_feel)
#we were previously linking against the entire tracktion_engine and including
# via git submodules. this was a source of many headaches and we only use a small
# portion of the library so i moved the useful files here and removed the submodule
target_include_directories(SharedCode
        INTERFACE
        third_party/tracktion_engine)
# This is where you can set preprocessor definitions for JUCE and your plugin
target_compile_definitions(SharedCode
    INTERFACE
        JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1

    # JUCE_WEB_BROWSER and JUCE_USE_CURL off by default
    JUCE_WEB_BROWSER=0  # If you set this to 1, add `NEEDS_WEB_BROWSER TRUE` to the `juce_add_plugin` call
    JUCE_USE_CURL=0     # If you set this to 1, add `NEEDS_CURL TRUE` to the `juce_add_plugin` call
    JUCE_VST3_CAN_REPLACE_VST2=0
#        JUCE_DUMP_MOUSE_EVENTS=1
    # Uncomment if you are paying for a an Indie/Pro license or releasing under GPLv3
    # JUCE_DISPLAY_SPLASH_SCREEN=0

    # lets the app known if we're Debug or Release
    CMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE}"
    VERSION="${CURRENT_VERSION}"

    # JucePlugin_Name is for some reason doesn't use the nicer PRODUCT_NAME
    PRODUCT_NAME_WITHOUT_VERSION="Pamplejuce"
)

# Link to any other modules you added (with juce_add_module) here!
# Usually JUCE modules must have PRIVATE visibility
# See https://github.com/juce-framework/JUCE/blob/master/docs/CMake%20API.md#juce_add_module
# However, with Pamplejuce, you'll link modules to SharedCode with INTERFACE visibility
# This allows the JUCE plugin targets and the Tests target to link against it
# Link to any other modules you added (with juce_add_module) here!
# Usually JUCE modules must have PRIVATE visibility
# See https://github.com/juce-framework/JUCE/blob/master/docs/CMake%20API.md#juce_add_module
# However, with bitKlavier2, you'll link modules to SharedCode with INTERFACE visibility
# This allows the JUCE plugin targets and the Tests target to link against it
set(CHOWDSP_DEPENDENCIES
        chowdsp::chowdsp_plugin_base
        chowdsp::chowdsp_plugin_state
        chowdsp::chowdsp_sources
        chowdsp::chowdsp_plugin_utils
        chowdsp::chowdsp_gui

        chowdsp::chowdsp_data_structures
)
set(JUCE_DEPENDENCIES
        juce_audio_utils
        juce_audio_processors
        juce_dsp
        juce_gui_basics
        juce_gui_extra
        juce_opengl
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags

)


target_link_libraries(SharedCode
    INTERFACE
    Assets

        ${JUCE_DEPENDENCIES}
        ${CHOWDSP_DEPENDENCIES}
    melatonin_inspector

    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
    LEAF_modules)
target_compile_definitions(LEAF_modules PRIVATE LEAF_USE_DYNAMIC_ALLOCATION=1)
# Link the JUCE plugin targets our SharedCode target
target_link_libraries("${PROJECT_NAME}" PRIVATE SharedCode)

# IPP support, comment out to disable
#include(PamplejuceIPP)

# Everything related to the tests target
include(Tests)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/third_party/rtmidi)
target_link_libraries(Tests PRIVATE rtmidi)
# A separate target for Benchmarks (keeps the Tests target fast)
include(Benchmarks)

# Output some config for CI (like our PRODUCT_NAME)
include(GitHubENV)
# Get the C compiler path
message("C Compiler: ${CMAKE_C_COMPILER}")

# Get the C++ compiler path
message("C++ Compiler: ${CMAKE_CXX_COMPILER}")

# Get the C++ compiler id
message("C++ Compiler ID: ${CMAKE_CXX_COMPILER_ID}")

# Get the C++ compiler version
message("C++ Compiler Version: ${CMAKE_CXX_COMPILER_VERSION}")

set(CMAKE_CXX_STANDARD 17)

# Override SharedCodeDefaults -Ofast settings per config
target_compile_options(SharedCode INTERFACE
        $<$<CONFIG:Release>:-O3 -fno-fast-math>
        $<$<CONFIG:RelWithDebInfo>:-O1 -g -fno-fast-math>
)


set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address -g")

# Removes optimizations ?
#set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -O0")
#set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} -O0")

#if(APPLE)
#    set(DEBUG_ENTITLEMENTS "${CMAKE_SOURCE_DIR}/cmake/debug.entitlements")
#    set(STANDALONE_TGT "${PROJECT_NAME}_Standalone")
#
#    if(TARGET "${STANDALONE_TGT}")
#        add_custom_command(TARGET "${STANDALONE_TGT}" POST_BUILD
#                COMMAND /bin/sh -c
#                "if [ \"$<CONFIG>\" = \"Debug\" ]; then \
#                /usr/bin/codesign --force --deep --sign - \
#                  --entitlements \"${DEBUG_ENTITLEMENTS}\" \
#                  \"$<TARGET_BUNDLE_DIR:${STANDALONE_TGT}>\"; \
#             fi"
#                VERBATIM
#        )
#    endif()
#endif()
if(APPLE)
    set(STANDALONE_TGT "${PROJECT_NAME}_Standalone")

    if(TARGET "${STANDALONE_TGT}")
        add_custom_command(TARGET "${STANDALONE_TGT}" POST_BUILD
                COMMAND /bin/sh -c
                "if [ \"$<CONFIG>\" = \"Debug\" ]; then \
           build_dir=\"$<TARGET_PROPERTY:${STANDALONE_TGT},BINARY_DIR>\"; \
           artefacts_dir=\"$build_dir/${PROJECT_NAME}_artefacts\"; \
           juce_codegen_dir=\"$artefacts_dir/JuceLibraryCode\"; \
           if [ ! -d \"$juce_codegen_dir\" ]; then \
             echo \"ERROR: JUCE codegen dir not found: $juce_codegen_dir\"; \
             exit 1; \
           fi; \
           base_ent=\"$(find \"$juce_codegen_dir\" -maxdepth 2 -name '*Standalone*.entitlements' -print -quit)\"; \
           if [ -z \"$base_ent\" ]; then \
             echo \"ERROR: Could not find Standalone entitlements under $juce_codegen_dir\"; \
             echo \"       Available entitlements:\"; \
             find \"$juce_codegen_dir\" -maxdepth 2 -name '*.entitlements' -print || true; \
             exit 1; \
           fi; \
           debug_ent=\"$artefacts_dir/JuceLibraryCode/${STANDALONE_TGT}.debug.entitlements\"; \
           cp \"$base_ent\" \"$debug_ent\"; \
           /usr/libexec/PlistBuddy -c \"Add :com.apple.security.get-task-allow bool true\" \"$debug_ent\" 2>/dev/null || \
           /usr/libexec/PlistBuddy -c \"Set :com.apple.security.get-task-allow true\" \"$debug_ent\"; \
           /usr/bin/codesign --force --deep --sign - \
             --entitlements \"$debug_ent\" \
             \"$<TARGET_BUNDLE_DIR:${STANDALONE_TGT}>\"; \
         fi"
                VERBATIM
                COMMENT "Debug ad-hoc codesign ${STANDALONE_TGT} with JUCE entitlements + get-task-allow"
        )
    endif()
endif()

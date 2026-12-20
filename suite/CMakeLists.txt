cmake_minimum_required(VERSION 3.22)
project(LGNSuite VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
endif()

if(DEFINED JUCE_DIR)
  add_subdirectory(${JUCE_DIR} juce EXCLUDE_FROM_ALL)
else()
  include(FetchContent)
  FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.9 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(juce)
endif()
include(${CMAKE_CURRENT_LIST_DIR}/../shared/station/station.cmake)

set(LGN_FORMATS VST3)
if(APPLE)
  list(APPEND LGN_FORMATS AU)
endif()

set(LGN_DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0)
set(LGN_PLUGINS "")

# lgn_plugin(<target> <4-char code> <product name> <bundle suffix> <vst3 categories, | separated> <source>)
# Add INSTRUMENT after the source for a MIDI-driven instrument (no audio input).
function(lgn_plugin target code product bundle categories source)
  string(REPLACE "|" ";" cats "${categories}")
  set(is_synth FALSE)
  set(needs_midi FALSE)
  set(au_type kAudioUnitType_Effect)
  if("MIDI" IN_LIST ARGN)        # an effect that also listens to MIDI notes
    set(needs_midi TRUE)
    set(au_type kAudioUnitType_MusicEffect)
  endif()
  if("INSTRUMENT" IN_LIST ARGN)
    set(is_synth TRUE)
    set(needs_midi TRUE)
    set(au_type kAudioUnitType_MusicDevice)
  endif()
  juce_add_plugin(${target}
    COMPANY_NAME "LGN"
    BUNDLE_ID "com.lgn.${bundle}"
    PLUGIN_MANUFACTURER_CODE Lgnx
    PLUGIN_CODE ${code}
    FORMATS ${LGN_FORMATS}
    PRODUCT_NAME "${product}"
    IS_SYNTH ${is_synth}
    NEEDS_MIDI_INPUT ${needs_midi}
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES ${cats}
    AU_MAIN_TYPE ${au_type})
  target_sources(${target} PRIVATE common/Suite.cpp ${source})
  target_include_directories(${target} PRIVATE common dsp)
  station_use(${target})
  target_compile_definitions(${target} PUBLIC ${LGN_DEFS})
  target_link_libraries(${target} PRIVATE juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
  if(MSVC)
    target_compile_options(${target} PRIVATE /utf-8)
  endif()

  # Headless host test: loads the plugin, plays audio at several rates and block sizes, fuzzes every parameter,
  # round-trips state and renders the editor to PNG.
  juce_add_console_app(${target}_host PRODUCT_NAME "${target}_host")
  target_sources(${target}_host PRIVATE common/Suite.cpp ${source} tests/host_test.cpp)
  target_include_directories(${target}_host PRIVATE common dsp)
  target_compile_definitions(${target}_host PRIVATE ${LGN_DEFS} JucePlugin_Name="${product}" JUCE_MODAL_LOOPS_PERMITTED=1)
  target_link_libraries(${target}_host PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
  station_use(${target}_host)
  set_target_properties(${target}_host PROPERTIES EXCLUDE_FROM_ALL TRUE)

  set(LGN_PLUGINS ${LGN_PLUGINS} ${target} PARENT_SCOPE)
endfunction()

lgn_plugin(LGN_EQ         LgEq "LGN EQ"         eq        "Fx|EQ"          eq/EqPlugin.cpp)
lgn_plugin(LGN_Compressor LgCp "LGN Compressor" comp      "Fx|Dynamics"    comp/CompPlugin.cpp)
lgn_plugin(LGN_DeEsser    LgDs "LGN De-Esser"   deesser   "Fx|Dynamics"    deess/DeEssPlugin.cpp)
lgn_plugin(LGN_Saturator  LgSt "LGN Saturator"  saturator "Fx|Distortion"  saturate/SatPlugin.cpp)
lgn_plugin(LGN_Reverb     LgRv "LGN Reverb"     reverb    "Fx|Reverb"      verb/VerbPlugin.cpp)
lgn_plugin(LGN_Delay      LgDl "LGN Delay"      delay     "Fx|Delay"       delay/DelayPlugin.cpp)
lgn_plugin(LGN_Limiter    LgLm "LGN Limiter"    limiter   "Fx|Dynamics"    limit/LimitPlugin.cpp)
lgn_plugin(LGN_Clipper    LgCl "LGN Clipper"    clipper   "Fx|Dynamics"    clip/ClipPlugin.cpp)
lgn_plugin(LGN_Freeze     LgFz "LGN Freeze"     freeze    "Fx"             freeze/FreezePlugin.cpp MIDI)
lgn_plugin(LGN_Snap       LgSn "LGN Snap"       snap      "Fx|Dynamics"    snap/SnapPlugin.cpp)
lgn_plugin(LGN_Width      LgWd "LGN Width"      width     "Fx|Spatial"     width/WidthPlugin.cpp)
lgn_plugin(LGN_Mod        LgMo "LGN Mod"        mod       "Fx|Modulation"  mod/ModPlugin.cpp)
lgn_plugin(LGN_Meter      LgMt "LGN Meter"      meter     "Fx|Analyzer"    meter/MeterPlugin.cpp)
lgn_plugin(LGN_Multiband  LgMb "LGN Multiband"  multiband "Fx|Dynamics"    multiband/MultibandPlugin.cpp)
lgn_plugin(LGN_Gravity    LgGv "LGN Gravity"    gravity   "Fx|Pitch Shift" gravity/GravityPlugin.cpp)
lgn_plugin(LGN_Duck       Duck "LGN Duck"       duck      "Fx|Dynamics"    duck/DuckPlugin.cpp)
lgn_plugin(LGN_Fret       Fret "LGN Fret"       fret      "Instrument|Synth" fret/FretPlugin.cpp INSTRUMENT)
lgn_plugin(LGN_Haze       LgHz "LGN Haze"       haze      "Instrument|Synth" haze/HazePlugin.cpp INSTRUMENT)
lgn_plugin(LGN_Strike     LgSk "LGN Strike"     strike    "Instrument|Drum" strike/StrikePlugin.cpp INSTRUMENT)
lgn_plugin(LGN_Distance   LgDt "LGN Distance"   distance  "Fx|Spatial"     distance/DistancePlugin.cpp)
lgn_plugin(LGN_Era        LgEr "LGN Era"        era       "Fx|Distortion"  era/EraPlugin.cpp)
lgn_plugin(LGN_Swing      LgSw "LGN Swing"      swing     "Fx"             swing/SwingPlugin.cpp)
lgn_plugin(LGN_Mood       LgMd "LGN Mood"       mood      "Fx|Pitch Shift" mood/MoodPlugin.cpp)
lgn_plugin(LGN_Flipside   LgFs "LGN Flipside"   flipside  "Fx"             flipside/FlipsidePlugin.cpp MIDI)
lgn_plugin(LGN_Progression LgPg "LGN Progression" progression "Instrument|Synth" progression/ProgressionPlugin.cpp INSTRUMENT)
lgn_plugin(LGN_Bassline LgBl "LGN Bassline"  bassline  "Instrument|Synth" bassline/BasslinePlugin.cpp INSTRUMENT)
lgn_plugin(LGN_Melody     LgMl "LGN Melody"     melody    "Instrument|Synth" melody/MelodyPlugin.cpp INSTRUMENT)
lgn_plugin(LGN_Brass      LgBr "LGN Brass"      brass     "Instrument|Sampler" brass/BrassPlugin.cpp INSTRUMENT)
lgn_plugin(LGN_Resonator  LgRs "LGN Resonator"  resonator "Fx|Filter"      resonator/ResonatorPlugin.cpp MIDI)
lgn_plugin(LGN_Chop       LgCh "LGN Chop"       chop      "Instrument|Sampler" chop/ChopPlugin.cpp INSTRUMENT)
lgn_plugin(LGN_Pixel      LgPx "LGN Pixel"      pixel     "Instrument|Synth" pixel/PixelPlugin.cpp INSTRUMENT)
lgn_plugin(LGN_Gagaku     LgGk "LGN Gagaku"     gagaku    "Instrument|Sampler" gagaku/GagakuPlugin.cpp INSTRUMENT)
lgn_plugin(LGN_Found      LgFd "LGN Found"      found     "Instrument|Sampler" found/FoundPlugin.cpp INSTRUMENT)
lgn_plugin(LGN_Strings    LgSr "LGN Strings"    strings   "Instrument|Sampler" strings/StringsPlugin.cpp INSTRUMENT)
lgn_plugin(LGN_Woodwinds  LgWw "LGN Woodwinds"  woodwinds "Instrument|Sampler" woodwinds/WoodwindsPlugin.cpp INSTRUMENT)
lgn_plugin(LGN_Mallets    LgMa "LGN Mallets"    mallets   "Instrument|Sampler" mallets/MalletsPlugin.cpp INSTRUMENT)
lgn_plugin(LGN_Bass       LgBa "LGN Bass"       bass      "Instrument|Sampler" bass/BassPlugin.cpp INSTRUMENT)
lgn_plugin(LGN_Keys       LgKy "LGN Keys"       keys      "Instrument|Synth" keys/KeysPlugin.cpp INSTRUMENT)

# LGN Gagaku's 3D stage: the rendered scene and its pipe map (gagaku/scene/*.py rebuilds them in Blender)
juce_add_binary_data(GagakuData HEADER_NAME GagakuData.h NAMESPACE GagakuData SOURCES gagaku/assets/sho_scene.jpg gagaku/assets/sho_ids.png gagaku/assets/ryuteki_scene.jpg gagaku/assets/ryuteki_ids.png gagaku/assets/komabue_scene.jpg gagaku/assets/komabue_ids.png gagaku/assets/hichiriki_scene.jpg gagaku/assets/hichiriki_ids.png gagaku/assets/shakuhachi_scene.jpg gagaku/assets/shakuhachi_ids.png gagaku/assets/koto_scene.jpg gagaku/assets/koto_ids.png gagaku/assets/gakuso_scene.jpg gagaku/assets/gakuso_ids.png gagaku/assets/biwa_scene.jpg gagaku/assets/biwa_ids.png gagaku/assets/shamisen_scene.jpg gagaku/assets/shamisen_ids.png gagaku/assets/drums_scene.jpg gagaku/assets/drums_ids.png gagaku/assets/taiko_scene.jpg gagaku/assets/taiko_ids.png gagaku/assets/temple_scene.jpg gagaku/assets/temple_ids.png)
set_target_properties(GagakuData PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(LGN_Gagaku PRIVATE GagakuData)
target_link_libraries(LGN_Gagaku_host PRIVATE GagakuData)

# Stem separation for LGN Chop: Demucs v4 inference (demucs.cpp, MIT) on Eigen (MPL2), built optimised on its own.
file(GLOB LGN_DEMUCS_SRC CONFIGURE_DEPENDS third_party/demucs/*.cpp)
add_library(lgn_demucs STATIC ${LGN_DEMUCS_SRC} chop/Stems.cpp)
target_include_directories(lgn_demucs PUBLIC chop PRIVATE third_party/demucs third_party/eigen)
set_target_properties(lgn_demucs PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_definitions(lgn_demucs PRIVATE NDEBUG EIGEN_MPL2_ONLY)
if(MSVC)
  target_compile_options(lgn_demucs PRIVATE /O2 /Ob2 /arch:AVX2 /fp:fast /bigobj /W0 /EHsc /utf-8)
  target_compile_definitions(lgn_demucs PRIVATE _USE_MATH_DEFINES NOMINMAX)
elseif(APPLE)
  # Apple's Accelerate BLAS runs the big matrix products on the AMX units; Intel slice gets AVX2 + FMA
  target_compile_options(lgn_demucs PRIVATE -O3 -w "SHELL:-Xarch_x86_64 -mavx2" "SHELL:-Xarch_x86_64 -mfma")
  target_compile_definitions(lgn_demucs PRIVATE EIGEN_USE_BLAS)
  target_link_libraries(lgn_demucs PUBLIC "-framework Accelerate")
else()
  target_compile_options(lgn_demucs PRIVATE -O3 -w -mavx2 -mfma)
endif()
add_executable(lgn_stems_bench EXCLUDE_FROM_ALL tests/stems_bench.cpp)
target_link_libraries(lgn_stems_bench PRIVATE lgn_demucs)
foreach(t LGN_Chop LGN_Chop_host)
  target_link_libraries(${t} PRIVATE lgn_demucs)
  target_include_directories(${t} PRIVATE third_party/signalsmith chop)
  target_compile_definitions(${t} PRIVATE JUCE_USE_MP3AUDIOFORMAT=1)
endforeach()

# DSP unit tests (no JUCE).
add_executable(lgn_dsp_test EXCLUDE_FROM_ALL tests/dsp_test.cpp)
target_include_directories(lgn_dsp_test PRIVATE dsp third_party/signalsmith)

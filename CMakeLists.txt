# Copyright (c) 2024，D-Robotics.
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

cmake_minimum_required(VERSION 3.5)

# Default to C99
if(NOT CMAKE_C_STANDARD)
  set(CMAKE_C_STANDARD 99)
endif()

# Default to C++17
if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()

set(SHERPA_PATH_LIST ${CMAKE_SOURCE_DIR}/sherpa-onnx ${CMAKE_SOURCE_DIR}/sherpa-onnx-master)
message(STATUS ${CMAKE_SOURCE_DIR}/sherpa-onnx)
foreach(dir ${SHERPA_PATH_LIST})
    if(EXISTS "${dir}")
        set(SHERPA_PATH "${dir}")
        break()
    endif()
endforeach()
set(CC_PATH ${SHERPA_PATH}/sherpa-onnx/csrc)


file(GLOB DEP_INCLUDE_DIRS  
    ${SHERPA_PATH}/build/_deps/*-src/src/include
    ${SHERPA_PATH}/build/_deps/*-src/include
    ${SHERPA_PATH}/build/_deps/*-src
    ${SHERPA_PATH}/build/_deps/*-src/src
)

add_definitions(-DSHERPA_ONNX_ENABLE_ALSA=1)
#option(SHERPA_ONNX_ENABLE_TTS "Enable TTS (text-to-speech) support" ON)

include_directories(
  ${DEP_INCLUDE_DIRS}
  ${SHERPA_PATH}
)

link_directories(
  ${SHERPA_PATH}/build/lib
  ${SHERPA_PATH}/build/_deps/onnxruntime-src/lib
  ${SHERPA_PATH}/build/lib
)

add_executable(test_demo
  test.cpp
  ${CC_PATH}/alsa-play.cc
)

set(KWS_LIB  sherpa-onnx-core
  kaldi-native-fbank-core
  kissfft-float
  asound
  fstfar
  fst
  sherpa-onnx-kaldifst-core
  cppinyin_core
  onnxruntime
  espeak-ng
  ucd
  piper_phonemize
  pthread
  kaldi-decoder-core 
  ssentencepiece_core)

target_link_libraries(test_demo
   pthread ${KWS_LIB} 
)


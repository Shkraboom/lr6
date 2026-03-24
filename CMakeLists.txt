cmake_minimum_required(VERSION 3.16)
project(lr6_qt LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(QCP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/qcustomplot")
list(APPEND CMAKE_AUTOUIC_SEARCH_PATHS "${QCP_DIR}")

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets PrintSupport)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets PrintSupport)

# FFTW3
set(FFTW3_USE_OK OFF)
find_library(FFTW3_LIB NAMES fftw3 libfftw3 fftw3-3
  PATHS /usr/local/lib /opt/homebrew/lib
  HINTS $ENV{HOME}/brew/lib $ENV{FFTW3_ROOT} "$ENV{FFTW3_ROOT}/lib")
find_path(FFTW3_INC NAMES fftw3.h
  PATHS /usr/local/include /opt/homebrew/include
  HINTS $ENV{HOME}/brew/include $ENV{FFTW3_ROOT} "$ENV{FFTW3_ROOT}/include")
if(FFTW3_LIB AND FFTW3_INC)
  set(FFTW3_USE_OK ON)
  set(FFTW3_LIBRARIES ${FFTW3_LIB})
  set(FFTW3_INCLUDE_DIRS ${FFTW3_INC})
endif()
if(NOT FFTW3_USE_OK)
  find_package(PkgConfig QUIET)
  if(PkgConfig_FOUND)
    pkg_check_modules(FFTW3 QUIET fftw3)
    if(FFTW3_FOUND)
      set(FFTW3_USE_OK ON)
    endif()
  endif()
endif()

if(NOT FFTW3_USE_OK)
  message(FATAL_ERROR "FFTW3 not found. Install fftw (e.g. brew install fftw) or set FFTW3_ROOT.")
endif()

add_executable(lr6
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    param.cpp
    param.h
    calcfft.cpp
    calcfft.h
    ${QCP_DIR}/qcustomplot.cpp
    ${QCP_DIR}/qcustomplot.h
)

target_include_directories(lr6 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${QCP_DIR}
)
if(FFTW3_INCLUDE_DIRS)
  target_include_directories(lr6 PRIVATE ${FFTW3_INCLUDE_DIRS})
endif()
if(FFTW3_LIBRARY_DIRS)
  target_link_directories(lr6 PRIVATE ${FFTW3_LIBRARY_DIRS})
endif()

target_link_libraries(lr6 PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::PrintSupport
    ${FFTW3_LIBRARIES}
)

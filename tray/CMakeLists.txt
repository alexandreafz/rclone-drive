cmake_minimum_required(VERSION 3.16)
project(drive-tray VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Concurrent)

add_executable(drive-tray
  main.cpp
  backupmanager.cpp backupmanager.h
  dialogs.cpp dialogs.h
  drivebrowser.cpp drivebrowser.h
  icons.cpp icons.h
  log.cpp log.h
  sizescan.cpp sizescan.h
  mainwindow.cpp mainwindow.h
  rcclient.cpp rcclient.h
  service.cpp service.h
  settings.cpp settings.h
  watcher.cpp watcher.h
)
target_compile_options(drive-tray PRIVATE -Wall -Wextra)
target_link_libraries(drive-tray PRIVATE Qt6::Widgets Qt6::Network Qt6::Concurrent)
install(TARGETS drive-tray RUNTIME DESTINATION bin)

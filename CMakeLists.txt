cmake_minimum_required(VERSION 3.10)
project(Spectra_LoRa)
set(CMAKE_CXX_STANDARD 11)

add_subdirectory(RadioLib)
add_executable(Spectra_LoRa_Tx transmit.cpp)

target_link_libraries(Spectra_LoRa_Tx RadioLib lgpio)
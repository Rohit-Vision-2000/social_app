cmake_minimum_required(VERSION 3.10)
project(ChatApplication)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Project Components ---
# Add subdirectories for each component
add_subdirectory(server)
add_subdirectory(client)

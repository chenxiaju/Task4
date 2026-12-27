cmake_minimum_required(VERSION 3.16)
project(count_action_pkg)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_action REQUIRED)
find_package(rosidl_default_generators REQUIRED)

rosidl_generate_interfaces(${PROJECT_NAME}
  "action/CountUp.action"
)

add_executable(count_server src/count_server.cpp)
target_include_directories(count_server PRIVATE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/rosidl_generator_cpp>
)
target_link_libraries(count_server PRIVATE
  rclcpp::rclcpp
  rclcpp_action::rclcpp_action
  ${PROJECT_NAME}__rosidl_typesupport_cpp
)

add_executable(count_client src/count_client.cpp)
target_include_directories(count_client PRIVATE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/rosidl_generator_cpp>
)
target_link_libraries(count_client PRIVATE
  rclcpp::rclcpp
  rclcpp_action::rclcpp_action
  ${PROJECT_NAME}__rosidl_typesupport_cpp
)

install(TARGETS
  count_server
  count_client
  DESTINATION lib/${PROJECT_NAME}
)

ament_package()
# Build examples

add_executable(parse_value EXCLUDE_FROM_ALL parse_value.cpp)
target_link_libraries(parse_value PRIVATE ${PROJECT_NAME})

add_custom_target(examples
    DEPENDS parse_value)

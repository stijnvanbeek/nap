add_subdirectory(thirdparty/oscpack)

# Link statically to both dynamic and static module targets
target_link_import_library(${PROJECT_NAME} oscpack_static)
target_link_libraries(${static_target} INTERFACE oscpack_static)

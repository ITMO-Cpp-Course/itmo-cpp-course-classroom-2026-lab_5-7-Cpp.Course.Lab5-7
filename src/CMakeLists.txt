add_library(resource_core STATIC
        resource_core/src/document.cpp
        resource_core/src/document_builder.cpp
        resource_core/src/index_store.cpp
        resource_core/src/inverted_index.cpp
        resource_core/src/update_transaction.cpp
)

target_compile_features(resource_core PUBLIC cxx_std_23)

target_include_directories(resource_core
        PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/resource_core/include
)

target_link_libraries(resource_core PRIVATE project_warnings)

if (TARGET project_sanitizers)
    target_link_libraries(resource_core PRIVATE project_sanitizers)
endif ()

set(TARGET_NAME tsdb)
add_library(${TARGET_NAME} STATIC)

target_include_directories(${TARGET_NAME} PUBLIC
        "inc"
        )

target_include_directories(${TARGET_NAME} PRIVATE
        "inc/tsdb"
        "src/config"
        "src/file_opt"
        "src/point_id"
        "src/storage"
        "src/storage/comp_data"
        "src/storage/normal_data"
        "../lib"
        )

target_sources(${TARGET_NAME} PRIVATE 
    "src/xtsdb_api.cc"
    "src/config/config_param.cc"
    "src/file_opt/mem_map_file.cpp"
    "src/file_opt/os_file.cpp"
    "src/point_id/spot_manager.cc"
    "src/storage/comp_data/comp_data_part.cc"
    "src/storage/comp_data/comp_part_builder.cc"
    "src/storage/comp_data/uncomp_data_page.cc"
    "src/storage/normal_data/normal_data_page.cc"
    "src/storage/normal_data/normal_data_part.cc"
    "src/storage/normal_data/normal_part_idx.cc"
)

link_directories("../lib")
target_link_libraries(${TARGET_NAME} PUBLIC string file time zstd)

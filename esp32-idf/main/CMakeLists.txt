idf_component_register(SRCS 
                        "ble_server.c"
                        "main.c"
                        "max30100.c"
                    INCLUDE_DIRS ".")
target_compile_definitions(${COMPONENT_LIB} PRIVATE 
            CONFIG_EXAMPLE_GATTS_NOTIFY_THROUGHPUT=1
            CONFIG_EXAMPLE_GATTC_WRITE_THROUGHPUT=1)
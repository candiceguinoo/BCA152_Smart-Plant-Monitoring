idf_component_register(
    SRCS
        "src/moisture.c"
        "src/validity.c"
        "src/state.c"
        "src/policy.c"
        "src/format.c"
        "src/dht11_frame.c"
        "src/retry.c"
        "src/json_text.c"
        "src/notify_result.c"
    INCLUDE_DIRS "include"
)
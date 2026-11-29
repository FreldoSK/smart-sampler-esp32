idf_component_register(
    SRCS
        "main.cpp"
        "board.cpp"
        "random_utils.cpp"
        "report.cpp"
        "rl_agent.cpp"
        "sensor_node.cpp"
        "temperature_signal.cpp"
    INCLUDE_DIRS "." "models"
    REQUIRES esp_driver_gpio esp_timer esp_hw_support
)

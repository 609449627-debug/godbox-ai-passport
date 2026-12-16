idf_component_register(
    SRCS "main.c" "gb_session.c" "gb_world.c" "gb_motion.c" "gb_draw.c"
    INCLUDE_DIRS "."
    PRIV_INCLUDE_DIRS "../assets/fonts" "../components/bsp/src"
    REQUIRES bsp esp_lcd esp_timer esp_rom nvs_flash
    EMBED_FILES "../assets/images/godbox/gb_art.bin"
)

if(first STREQUAL second OR NOT EXISTS "${first}/assets/mask.json" OR NOT EXISTS "${second}/assets/mask.json")
    message(FATAL_ERROR "Packaged games must each get their own assets")
endif()

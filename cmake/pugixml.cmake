include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
set(PUGIXML_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(PUGIXML_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(pugixml
    URL https://codeload.github.com/zeux/pugixml/tar.gz/c8033ce9d039e7f9d134877c363397b3cfe20816
    URL_HASH SHA256=4ae8941bc2c19e176c13153e5f53cefa8498aacab0063823b1efdebc719797d9
)
FetchContent_MakeAvailable(pugixml)

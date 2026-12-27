cmake_minimum_required(VERSION 3.18)
project(mspacman C CXX)
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# the C++ library inside the program, so that it runs on a PC without Visual Studio
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)

# zlib 1.2.6 with its minizip, the versions inside libfmk.so ("inflate 1.2.6", "unzip 1.01"; minizip 1.1 keeps the 1.01 API).
# Only the sources are used: SOURCE_SUBDIR names a folder zlib does not have, so its own CMake file is not run.
FetchContent_Declare(zlib URL https://github.com/madler/zlib/archive/refs/tags/v1.2.6.tar.gz DOWNLOAD_EXTRACT_TIMESTAMP TRUE SOURCE_SUBDIR no-cmake)
FetchContent_MakeAvailable(zlib)
set(ZLIB_DIR ${zlib_SOURCE_DIR})
add_library(zlib126 STATIC
  ${ZLIB_DIR}/adler32.c ${ZLIB_DIR}/compress.c ${ZLIB_DIR}/crc32.c ${ZLIB_DIR}/deflate.c ${ZLIB_DIR}/gzclose.c
  ${ZLIB_DIR}/gzlib.c ${ZLIB_DIR}/gzread.c ${ZLIB_DIR}/gzwrite.c ${ZLIB_DIR}/infback.c ${ZLIB_DIR}/inffast.c
  ${ZLIB_DIR}/inflate.c ${ZLIB_DIR}/inftrees.c ${ZLIB_DIR}/trees.c ${ZLIB_DIR}/uncompr.c ${ZLIB_DIR}/zutil.c
  ${ZLIB_DIR}/contrib/minizip/unzip.c ${ZLIB_DIR}/contrib/minizip/ioapi.c)
target_include_directories(zlib126 PUBLIC ${ZLIB_DIR} ${ZLIB_DIR}/contrib/minizip)
# 32-bit file functions (fopen/fseek) on every compiler, as the Android build used
target_compile_definitions(zlib126 PUBLIC USE_FILE32API NOCRYPT NOUNCRYPT PRIVATE _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_DEPRECATE)
# zlib 1.2.6 calls open/read/close/lseek without including the header that declares them (its configure script normally
# sets that up); minizip 1.1 narrows 64-bit offsets for its 32-bit file functions
if(MSVC)
  target_compile_options(zlib126 PRIVATE /FIio.h /wd4244)
else()
  target_compile_options(zlib126 PRIVATE -include unistd.h)
  if(MINGW)
    target_compile_options(zlib126 PRIVATE -Wno-attributes)  # zlib marks internals hidden, which PE files have no notion of
  endif()
endif()

# libpng 1.2.35, the version inside libfmk.so ("1.2.35"), on the zlib above
FetchContent_Declare(libpng URL https://github.com/pnggroup/libpng/archive/refs/tags/v1.2.35.tar.gz DOWNLOAD_EXTRACT_TIMESTAMP TRUE SOURCE_SUBDIR no-cmake)
FetchContent_MakeAvailable(libpng)
set(PNG_DIR ${libpng_SOURCE_DIR})
add_library(png1235 STATIC
  ${PNG_DIR}/png.c ${PNG_DIR}/pngerror.c ${PNG_DIR}/pngget.c ${PNG_DIR}/pngmem.c ${PNG_DIR}/pngpread.c ${PNG_DIR}/pngread.c
  ${PNG_DIR}/pngrio.c ${PNG_DIR}/pngrtran.c ${PNG_DIR}/pngrutil.c ${PNG_DIR}/pngset.c ${PNG_DIR}/pngtrans.c ${PNG_DIR}/pngwio.c
  ${PNG_DIR}/pngwrite.c ${PNG_DIR}/pngwtran.c ${PNG_DIR}/pngwutil.c)
target_include_directories(png1235 PUBLIC ${PNG_DIR})
target_compile_definitions(png1235 PUBLIC PNG_NO_MMX_CODE PRIVATE _CRT_SECURE_NO_WARNINGS)
target_link_libraries(png1235 PUBLIC zlib126)
if(MSVC)
  target_compile_options(png1235 PRIVATE /wd4244 /wd4267)
endif()

# IJG libjpeg 6a, the version inside libfmk.so (JPEG_LIB_VERSION 61), decompression only; cmake/jconfig.h configures it
FetchContent_Declare(libjpeg URL https://github.com/libjpeg-turbo/ijg/archive/refs/tags/jpeg-6a.tar.gz DOWNLOAD_EXTRACT_TIMESTAMP TRUE SOURCE_SUBDIR no-cmake)
FetchContent_MakeAvailable(libjpeg)
set(JPEG_DIR ${libjpeg_SOURCE_DIR})
set(JPEG_SOURCES jcomapi jdapimin jdapistd jdcoefct jdcolor jddctmgr jdhuff jdinput jdmainct jdmarker jdmaster jdmerge jdphuff
  jdpostct jdsample jerror jidctflt jidctfst jidctint jidctred jmemmgr jmemnobs jquant1 jquant2 jutils)
list(TRANSFORM JPEG_SOURCES PREPEND ${JPEG_DIR}/)
list(TRANSFORM JPEG_SOURCES APPEND .c)
add_library(jpeg6a STATIC ${JPEG_SOURCES})
target_include_directories(jpeg6a PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/cmake ${JPEG_DIR})
target_compile_definitions(jpeg6a PRIVATE _CRT_SECURE_NO_WARNINGS)
if(MSVC)
  target_compile_options(jpeg6a PRIVATE /wd4244 /wd4267)
endif()

# FreeType 2.4.9, the version inside libfmk.so (FT_Library_Version gives 2.4.9), with its default options and modules:
# the same base parts as the game (the system, init, debug, base, bitmap and synthesis files) and every font driver
FetchContent_Declare(freetype URL https://github.com/freetype/freetype/archive/refs/tags/VER-2-4-9.tar.gz DOWNLOAD_EXTRACT_TIMESTAMP TRUE SOURCE_SUBDIR no-cmake)
FetchContent_MakeAvailable(freetype)
set(FT_DIR ${freetype_SOURCE_DIR})
set(FT_SOURCES base/ftsystem base/ftinit base/ftdebug base/ftbase base/ftbitmap base/ftsynth autofit/autofit bdf/bdf
  cff/cff cid/type1cid gzip/ftgzip lzw/ftlzw pcf/pcf pfr/pfr psaux/psaux pshinter/pshinter psnames/psnames raster/raster
  sfnt/sfnt smooth/smooth truetype/truetype type1/type1 type42/type42 winfonts/winfnt)
list(TRANSFORM FT_SOURCES PREPEND ${FT_DIR}/src/)
list(TRANSFORM FT_SOURCES APPEND .c)
add_library(freetype249 STATIC ${FT_SOURCES})
target_include_directories(freetype249 PUBLIC ${FT_DIR}/include)
target_compile_definitions(freetype249 PRIVATE FT2_BUILD_LIBRARY _CRT_SECURE_NO_WARNINGS)
if(MSVC)
  target_compile_options(freetype249 PRIVATE /wd4244 /wd4267 /wd4312)
else()
  target_compile_options(freetype249 PRIVATE -w)
endif()

# stb_vorbis 1.22 reads the .ogg music. (The game plays its sounds with FMOD, which is not free to use.)
add_library(stbvorbis STATIC third_party/stb_vorbis.c)
target_compile_definitions(stbvorbis PRIVATE STB_VORBIS_NO_STDIO STB_VORBIS_NO_PUSHDATA_API _CRT_SECURE_NO_WARNINGS)
if(MSVC)
  target_compile_options(stbvorbis PRIVATE /W0)
else()
  target_compile_options(stbvorbis PRIVATE -w)
endif()

# TinyXML 2.5.3, the version inside libfmk.so (it has TiXmlFOpen and TiXmlPrinter, and not the 2.6 attribute queries),
# built without STL like the game's. TINYXML_URL can name a local copy of the zip instead.
set(TINYXML_URL "https://downloads.sourceforge.net/project/tinyxml/tinyxml/2.5.3/tinyxml_2_5_3.zip" CACHE STRING "TinyXML 2.5.3 zip")
FetchContent_Declare(tinyxml URL ${TINYXML_URL}
  URL_HASH SHA256=143590aa5930c1326315fb9fe3c0aab316a43751a44582dedd69331004b2c6a1 DOWNLOAD_EXTRACT_TIMESTAMP TRUE SOURCE_SUBDIR no-cmake)
FetchContent_MakeAvailable(tinyxml)
set(TX_DIR ${tinyxml_SOURCE_DIR})
# The game's parser treats an attribute given twice as an error (the element and the rest of the document are not
# read), as TinyXML did before this release, where the later value replaces the earlier one. The parser is compiled
# from a copy with that one block changed back.
file(READ ${TX_DIR}/tinyxmlparser.cpp TX_PARSER)
string(FIND "${TX_PARSER}" "// Handle the strange case of double attributes:" TX_BEGIN)
string(FIND "${TX_PARSER}" "attributeSet.Add( attrib );" TX_END)
if(TX_BEGIN EQUAL -1 OR TX_END EQUAL -1)
  message(FATAL_ERROR "tinyxmlparser.cpp is not the expected TinyXML 2.5.3 source")
endif()
string(SUBSTRING "${TX_PARSER}" 0 ${TX_BEGIN} TX_HEAD)
string(SUBSTRING "${TX_PARSER}" ${TX_END} -1 TX_TAIL)
set(TX_PARSER "${TX_HEAD}if ( attributeSet.Find( attrib->Name() ) )\n\t\t\t{\n\t\t\t\tif ( document ) document->SetError( TIXML_ERROR_PARSING_ELEMENT, pErr, data, encoding );\n\t\t\t\tdelete attrib;\n\t\t\t\treturn 0;\n\t\t\t}\n\n\t\t\t${TX_TAIL}")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/tinyxml/tinyxmlparser.cpp.new "${TX_PARSER}")
configure_file(${CMAKE_CURRENT_BINARY_DIR}/tinyxml/tinyxmlparser.cpp.new ${CMAKE_CURRENT_BINARY_DIR}/tinyxml/tinyxmlparser.cpp COPYONLY)
add_library(tinyxml253 STATIC ${TX_DIR}/tinystr.cpp ${TX_DIR}/tinyxml.cpp ${TX_DIR}/tinyxmlerror.cpp ${CMAKE_CURRENT_BINARY_DIR}/tinyxml/tinyxmlparser.cpp)
target_include_directories(tinyxml253 PUBLIC ${TX_DIR})
target_compile_definitions(tinyxml253 PRIVATE _CRT_SECURE_NO_WARNINGS)
if(MSVC)
  target_compile_options(tinyxml253 PRIVATE /wd4244 /wd4267)
else()
  target_compile_options(tinyxml253 PRIVATE -w)
endif()

# Lua, for the players' scripts: the language and the libraries that they can use, without those for files and programs.
FetchContent_Declare(lua URL https://github.com/lua/lua/archive/refs/tags/v5.4.7.tar.gz DOWNLOAD_EXTRACT_TIMESTAMP TRUE SOURCE_SUBDIR no-cmake)
FetchContent_MakeAvailable(lua)
set(LUA_SOURCES)
foreach(NAME lapi lauxlib lbaselib lcode lcorolib lctype ldebug ldo ldump lfunc lgc llex lmathlib lmem lobject lopcodes lparser lstate
        lstring lstrlib ltable ltablib ltm lundump lutf8lib lvm lzio)
  list(APPEND LUA_SOURCES ${lua_SOURCE_DIR}/${NAME}.c)
endforeach()
add_library(lua547 STATIC ${LUA_SOURCES})
target_include_directories(lua547 PUBLIC ${lua_SOURCE_DIR})
if(MSVC)
  target_compile_definitions(lua547 PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# The game: libfmk.so rewritten as C++, one folder per namespace.
add_library(fmk STATIC
  src/Platform/Log.cpp
  src/NamcoWorksApi/Types/String.cpp
  src/NamcoWorksApi/Types/Bits.cpp
  src/NamcoWorksApi/Types/StringUTF8.cpp
  src/NamcoWorksApi/Streams/ApkManager.cpp
  src/NamcoWorksApi/Streams/Stream.cpp
  src/NamcoWorks/System/Crypter/CrypterClass.cpp
  src/NamcoWorks/System/Reflection/ClassLibrary.cpp
  src/NamcoWorks/System/Reflection/ClassRegistry.cpp
  src/NamcoWorks/System/Reflection/nwObject.cpp
  src/NamcoWorks/System/Events/EventDispatcher.cpp
  src/NamcoWorks/System/Events/EventHandlers.cpp
  src/NamcoWorks/System/Kernel/Kernel.cpp
  src/NamcoWorks/System/Kernel/Root.cpp
  src/NamcoWorks/System/Instruments/Profiler.cpp
  src/NamcoWorks/System/Configuration/DeviceProfile.cpp
  src/NamcoWorks/System/Rendering/Renderer.cpp
  src/NamcoWorks/System/Rendering/RenderContext.cpp
  src/NamcoWorks/System/Rendering/VertexFormat.cpp
  src/NamcoWorks/Modules/RendererOpenGL11/DefaultRendererOpenGL11.cpp
  src/NamcoWorks/Modules/BrowserLaunch.cpp
  src/NamcoWorks/Modules/BrowserManager.cpp
  src/NamcoWorks/Modules/Registry/nwRegistry.cpp
  src/NamcoWorks/Application/Page.cpp
  src/NamcoWorks/Application/Game.cpp
  src/Game/Achievements.cpp
  src/Game/AchievementsWidget.cpp
  src/Game/AttractPresentationPage.cpp
  src/Game/EULAPopupPage.cpp
  src/Game/LoadingPage.cpp
  src/Game/App.cpp
  src/Game/CBridge.cpp
  src/Game/Camera.cpp
  src/Game/CCoffeebreakLoop.cpp
  src/Game/CFruitAI.cpp
  src/Game/CGameLayoutCommon.cpp
  src/Game/CGameLoop.cpp
  src/Game/CGhostAI.cpp
  src/Game/CMaze.cpp
  src/Game/CProgressData.cpp
  src/Game/CPuckmanAI.cpp
  src/Game/CStageData.cpp
  src/Game/CustomMenuButton.cpp
  src/Game/CustomMenuPage.cpp
  src/Game/CustomMenuScrollableContainer.cpp
  src/Game/CustomScrollableText.cpp
  src/Game/GamePage.cpp
  src/Game/GradientLayer.cpp
  src/Game/InitialLoadingPage.cpp
  src/Game/LeaderboardSpecific.cpp
  src/Game/LogoPage.cpp
  src/Game/Maze.cpp
  src/Game/MazeWidget.cpp
  src/Game/MenuContinueGamePage.cpp
  src/Game/MenuGameWonPage.cpp
  src/Game/MenuHelpPage.cpp
  src/Game/MenuMainPage.cpp
  src/Game/MenuMyProfileAchievementsPage.cpp
  src/Game/MenuMyProfileHighscorePage.cpp
  src/Game/MenuMyProfilePage.cpp
  src/Game/MenuOptionsPage.cpp
  src/Game/MenuPausePage.cpp
  src/Game/MenuQuitAppConfirmPage.cpp
  src/Game/MenuQuitGameConfirmPage.cpp
  src/Game/MenuResultPage.cpp
  src/Game/MenuStartPage.cpp
  src/Game/MenuTutorialPage.cpp
  src/Game/PacManTEAPP.cpp
  src/Game/PacManTEWindow.cpp
  src/Game/ResourcesPool.cpp
  src/Game/SaveGame.cpp
  src/Game/SoundLoader.cpp
  src/Game/SuspendGameData.cpp
  src/Game/TitlePage.cpp
  src/Platform/AudioDevice.cpp
  src/Platform/AudioMixer.cpp
  src/Platform/GLES11.cpp
  src/NamcoWorks/Grin/nwUID.cpp
  src/NamcoWorks/Grin/Container.cpp
  src/NamcoWorks/Grin/GrinItem.cpp
  src/NamcoWorks/Grin/Widget.cpp
  src/NamcoWorks/Grin/ElasticScroller.cpp
  src/NamcoWorks/Grin/DynamicLayout.cpp
  src/NamcoWorks/Grin/LayeredWidget.cpp
  src/NamcoWorks/Grin/Desktop.cpp
  src/NamcoWorks/Grin/Appearance.cpp
  src/NamcoWorks/Grin/Features.cpp
  src/NamcoWorks/Grin/InputEvents.cpp
  src/NamcoWorks/Grin/KeyBinding.cpp
  src/NamcoWorks/Grin/Effects/GradientFill.cpp
  src/NamcoWorks/Grin/Layers/ColorLayer.cpp
  src/NamcoWorks/Grin/Layers/ImageLayer.cpp
  src/NamcoWorks/Grin/Layers/Layer.cpp
  src/NamcoWorks/Grin/Layers/MomongaLayer.cpp
  src/NamcoWorks/Grin/Layers/NineGridLayer.cpp
  src/NamcoWorks/Grin/Layers/TextLayer.cpp
  src/NamcoWorks/Grin/Standard/Button.cpp
  src/NamcoWorks/Grin/Standard/Frame.cpp
  src/NamcoWorks/Grin/Standard/HyperLink.cpp
  src/NamcoWorks/Grin/Standard/RichTextWidget.cpp
  src/NamcoWorks/Grin/Standard/SelectableList.cpp
  src/NamcoWorks/Grin/Standard/SizeWidget.cpp
  src/NamcoWorks/Grin/Standard/Static.cpp
  src/NamcoWorks/Grin/Standard/Timer.cpp
  src/NamcoWorks/Grin/Standard/Window.cpp
  src/NamcoWorks/System/Input/TouchOutputEvent.cpp
  src/NamcoWorks/Grin/WidgetEvent.cpp
  src/NamcoWorksApi/Threads/KrnThreadManager.cpp
  src/NamcoWorksApi/Time/HighResTimer.cpp
  src/NamcoWorksApi/Split.cpp
  src/Platform/JavaBridge.cpp
  src/zip/zip.cpp
  src/Mods/Drawing.cpp
  src/Mods/Effects.cpp
  src/Mods/GameLibrary.cpp
  src/Mods/MazeFile.cpp
  src/Mods/ModFolder.cpp
  src/Mods/Scripts.cpp
  src/NamcoWorks/System/IO/Paths.cpp
  src/NamcoWorks/System/IO/FileDescriptor.cpp
  src/NamcoWorks/System/IO/FileSystem.cpp
  src/NamcoWorks/System/IO/CRedirector.cpp
  src/NamcoWorks/System/Resources/ResourceData.cpp
  src/NamcoWorks/System/Resources/ResourceInfo.cpp
  src/NamcoWorks/System/Resources/ResourceItem.cpp
  src/NamcoWorks/System/Resources/ResourceManager.cpp
  src/NamcoWorks/System/Importers/DataImporter.cpp
  src/NamcoWorks/System/Importers/ImageImporter.cpp
  src/NamcoWorks/System/Importers/Font.cpp
  src/NamcoWorks/System/Importers/Momonga.cpp
  src/NamcoWorks/System/Text/JSON.cpp
  src/NamcoWorks/System/Text/TextManager.cpp
  src/NamcoWorks/System/Text/TextRenderer.cpp
  src/NamcoWorksApi/Types/Unicode.cpp
  src/NamcoWorksApi/Types/Color.cpp
  src/NamcoWorksApi/Math/Utils.cpp
  src/NamcoWorksApi/Math/Vector2.cpp
  src/NamcoWorksApi/Math/Vector3.cpp
  src/NamcoWorksApi/Math/Vector4.cpp
  src/NamcoWorksApi/Math/Quaternion.cpp
  src/NamcoWorksApi/Math/Matrix.cpp
  src/NamcoWorksApi/Math/Transform.cpp
  src/NamcoWorksApi/Math/Ray.cpp)
target_include_directories(fmk PUBLIC src)
target_link_libraries(fmk PUBLIC zlib126 png1235 jpeg6a freetype249 tinyxml253 stbvorbis lua547)
if(WIN32)
  target_link_libraries(fmk PUBLIC shell32 advapi32 user32 winmm)
endif()
if(MSVC)
  target_compile_definitions(fmk PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# Checks the rewritten parts on the real .apk before the window exists.
add_executable(apktest tools/apktest.cpp tools/GLRecorder.cpp)
target_link_libraries(apktest PRIVATE fmk)
if(MSVC)
  target_compile_definitions(apktest PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# Checks starting the game, apart from the others because it has to be the first thing its program does.
add_executable(starttest tools/starttest.cpp tools/GLRecorder.cpp)
target_link_libraries(starttest PRIVATE fmk)
if(MSVC)
  target_compile_definitions(starttest PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# Checks the players' own mazes, stages and scripts.
add_executable(modtest tools/modtest.cpp tools/GLRecorder.cpp)
target_link_libraries(modtest PRIVATE fmk)
if(MSVC)
  target_compile_definitions(modtest PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# The game. It is a windowed program that starts at main, for its command line.
if(WIN32)
  add_executable(mspacman WIN32 src/Platform/Main.cpp)
  target_link_libraries(mspacman PRIVATE fmk comdlg32 gdi32 ole32 opengl32)
  if(MSVC)
    target_compile_definitions(mspacman PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_link_options(mspacman PRIVATE /ENTRY:mainCRTStartup)
  endif()
endif()

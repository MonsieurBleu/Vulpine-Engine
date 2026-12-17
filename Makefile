#************** COMPILER SETUP VARIABLES **************#

# CC = /bin/time -f "\n\ttime : %e \n" clang++
CC = clang++
WFLAGS = -Wall -Wno-strict-aliasing 
WFLAGS += -Wno-delete-non-abstract-non-virtual-dtor  
WFLAGS += -Wno-unused-private-field
WFLAGS += -Wno-unused-lambda-capture 
WFLAGS += -Wno-delete-non-virtual-dtor
WFLAGS += -Wno-unused-variable
WFLAGS += -Wno-macro-redefined
WFLAGS += -Wno-c99-designator 
WFLAGS += -Wno-gnu-designator

ifeq ($(OS),Windows_NT)
	WFLAGS += -Wno-deprecated-declarations
endif

BUILD_DIR = 
OPTFLAGS =

ifeq ($(OS),Windows_NT)
	MKDIR = if not exist $(subst /,\,$(1)) mkdir $(subst /,\,$(1)) 2>nul || exit 0
else
	MKDIR = mkdir -p $(1)
endif

# JOLTFLAGS =  -DJPH_DEBUG_RENDERER=OFF -DJPH_PROFILE_ENABLED=OFF -DJPH_OBJECT_STREAM=OFF -DJPH_USE_VK=OFF -DPH_ENABLE_ASSERTS=OFF -DJPH_SHADER_OPTIMIZATION=OFF -DCROSS_PLATFORM_DETERMINISTIC=ON -DJPH_BUILD_SHARED_LIBS=ON
# JOLTFLAGS = -DJPH_SHARED_LIBRARY=ON -DJPH_USE_VK=OFF -DJPH_BUILD_SHARED_LIBS=OFF -DJPH_SHADER_OPTIMIZATION=OFF -DJPH_CROSS_PLATFORM_DETERMINISTIC=ON -DUSE_ASSERTS=OFF -DJPH_DEBUG_RENDERER=ON -DJPH_PROFILE_ENABLED=OFF -DJPH_OBJECT_STREAM=OFF 
# JOLTFLAGS = -DJPH_SHARED_LIBRARY=ON -DJPH_CROSS_PLATFORM_DETERMINISTIC=ON -DJPH_DEBUG_RENDERER=ON -DJPH_PROFILE_ENABLED=ON -DJPH_OBJECT_STREAM=ON

# JOLTFLAGS = -DJPH_SHARED_LIBRARY -DJPH_DISABLE_TEMP_ALLOCATOR -DJPH_DISABLE_CUSTOM_ALLOCATOR -DJPH_CROSS_PLATFORM_DETERMINISTIC -DJPH_USE_CPU_COMPUTE -DJPH_DEBUG_RENDERER -DJPH_OBJECT_STREAM
# JOLTFLAGS = -DJPH_SHARED_LIBRARY=ON -DJPH_CROSS_PLATFORM_DETERMINISTIC=ON -DJPH_USE_CPU_COMPUTE=ON -DJPH_DEBUG_RENDERER=ON -DJPH_OBJECT_STREAM=ON

# JOLTFLAGS = -DJPH_BUILD_SHARED_LIBRARY -DJPH_CROSS_PLATFORM_DETERMINISTIC -DJPH_DEBUG_RENDERER -DJPH_OBJECT_STREAM -DJPH_SHARED_LIBRARY -DJPH_USE_AVX -DJPH_USE_AVX2 -DJPH_USE_CPU_COMPUTE -DJPH_USE_F16C -DJPH_USE_LZCNT -DJPH_USE_SSE4_1 -DJPH_USE_SSE4_2 -DJPH_USE_TZCNT -DNDEBUG
# JOLTFLAGS = -DJPH_BUILD_SHARED_LIBRARY -DJPH_CROSS_PLATFORM_DETERMINISTIC -DJPH_DEBUG_RENDERER -DJPH_OBJECT_STREAM -DJPH_SHARED_LIBRARY -DNDEBUG
JOLTFLAGS = -DJPH_BUILD_SHARED_LIBRARY -DJPH_CROSS_PLATFORM_DETERMINISTIC -DJPH_DEBUG_RENDERER -DJPH_OBJECT_STREAM -DJPH_SHARED_LIBRARY -DNDEBUG 

RECASTFLAGS = -DDT_POLYREF64 -DDT_VIRTUAL_QUERYFILTER

CPPFLAGS = $(WFLAGS) --std=c++23 $(OPTFLAGS) -Wno-deprecated-declarations -fsized-deallocation $(JOLTFLAGS) $(RECASTFLAGS)
INCLUDE = -Iinclude -IexternalLibs -I../externalLibs

COMPILE_MODE = NONE

ifeq ($(OS),Windows_NT)
	COMPILE_MODE = Windows
else 
	COMPILE_MODE = Linux
endif

ifeq ($(GEXEC), Sanctia_WIN64.exe)
	COMPILE_MODE = Windows
endif

#  TODO : update links for windows

ifeq ($(COMPILE_MODE),Windows)
	LIBFLAGS = -L./ -Llibs/ -lmingw32 -lglew32 -lglfw3 -lglu32 -lopengl32 -lktx -lsoft_oal -pthread -lluajit -llua51 -lassimp -lJolt
	LINKFLAGS = ../Sanctia-Release/libglfw3.a ../Sanctia-Release/libglfw3dll.a
	VULPINE_LIB_NAME = libvulpineEngine_WIN64.a
else
	LIBFLAGS = -L./ -Llibs/ -lGLEW -lglfw3 -lGLU -lGL -lktx -lopenal -lgvc -lcgraph -lcdt -lluajit-5.1 -lassimp -lstdc++exp -lJolt -lRecast -lDetour -lDebugUtils -lDetourCrowd -lDetourTileCache
	LINKFLAGS = -Wl,-rpath,'$$ORIGIN/lib' -fuse-ld=mold -L/usr/local/lib/
	VULPINE_LIB_NAME = libvulpineEngine_UNIX.a
endif


ifeq ($(OS),Windows_NT)
	VULPINE_LIB_PATH = ..\$(BUILD_DIR)\$(VULPINE_LIB_NAME)
else
	VULPINE_LIB_PATH = ../$(BUILD_DIR)/$(VULPINE_LIB_NAME)
endif



#************** HELPER VARIABLE/FUNCTIONS **************#
rwildcard=$(foreach d,$(wildcard $(1:=/*)),$(call rwildcard,$d,$2) $(filter $(subst *,%,$2),$d))
ECHO = echo
BOLD = [1m
UNDERLINE = [4m
INVERSE = [7m
RESET = [0m
GREEN = [32m
RED = [31m
BLUE = [34m
CYAN = [36m
ORANGE = [38;5;208m

ifeq ($(OS),Windows_NT)
	STRDEC = 
# turns out printing in windows is really annoying, also the user could be using powershell or cmd
# which have different ways of printing
	ECHO_N = echo  
else 
	STRDEC = "
	ECHO_N = echo -n -e
endif

ESC=\x1b
CSI=${ESC}[
CLEAR_LINE=${CSI}2K${CSI}G
MOVE_UP=${CSI}1A
MOVE_DOWN=${CSI}1B

CR=

ifeq ($(OS),Windows_NT)
	TO_LIB_LINE = $(ECHO_N) .
	TO_PRO_LINE = $(ECHO_N) .
else
	TO_LIB_LINE = $(ECHO_N) ${STRDEC} ${MOVE_UP} ${CLEAR_LINE} \r ${STRDEC}
	TO_PRO_LINE = $(ECHO_N) ${STRDEC} ${CLEAR_LINE} \r ${STRDEC}
endif

# TO_PRO_LINE = bash -c 'lines=$$(tput lines); echo -e  "\033[2K\033[G"' 
# TO_LIB_LINE = bash -c 'lines=$$(tput lines); echo -e "\033[1A;1H\033[2K\033[G"'

BUILD_VULPINE      = ${TO_LIB_LINE} && echo ${STRDEC}${BOLD}${UNDERLINE}${ORANGE}-VULPINE LIBRARY BUILT-${RESET}${STRDEC}
BUILD_FILE_VULPINE = ${TO_LIB_LINE} && echo ${STRDEC}${BOLD}${ORANGE}Vulpine Module Built ${RESET}${STRDEC}
BUILD_FILE_GAME    = ${TO_PRO_LINE} && $(ECHO_N) ${STRDEC}${BOLD}${CYAN}Built ${RESET}${STRDEC} 
LINKING_EXECUTABLE = ${TO_PRO_LINE} && $(ECHO_N) ${STRDEC}${BOLD}${UNDERLINE}${BLUE}Linking${RESET}${STRDEC} 

BUILD_GAME    = ${TO_PRO_LINE} && $(ECHO_N) ${STRDEC}${BOLD}${CYAN}Builting $(GEXECP)...${RESET}${STRDEC} 
GAME_READY = ${TO_PRO_LINE} && echo ${STRDEC}${BOLD}${UNDERLINE}${BLUE}$(GEXECP) is now compiled and linked!${RESET}${STRDEC} 

DEPFLAGS_BASE = -MT $@ -MMD -MP -MF .deps
VDEPFLAGS = $(DEPFLAGS_BASE)/$*.d
GDEPFLAGS = $(DEPFLAGS_BASE)/game/$*.d
GDEPFLAGS_MAIN= $(DEPFLAGS_BASE)/game/main.d


#************** DEFINING SOURCE FILES **************#
VSOURCES = $(call rwildcard,src,*.cpp)
VOBJ = $(VSOURCES:src/%.cpp=obj/%.o)
DEPFILES := $(VSOURCES:src/%.cpp=.deps/%.d)


GSOURCES = $(call rwildcard,../src,*.cpp)
GOBJ = $(GSOURCES:../src/%.cpp=obj/game/%.o) obj/game/main.o $(VULPINE_LIB_PATH)
DEPFILES += $(GSOURCES:../src/%.cpp=.deps/game/%.d) .deps/game/main.d

$(DEPFILES):

include $(wildcard $(DEPFILES))



#************** VULPINE SHARED LIBRARY BUILDING **************#
vulpine : $(VOBJ)
# @$(CC) -shared $(VOBJ) $(LINKFLAGS) $(LIBFLAGS) -o $(VULPINE_LIB_PATH) 
	@ar rcs $(VULPINE_LIB_PATH) $(VOBJ)
	@$(BUILD_VULPINE)

$(VULPINE_LIB_PATH) : vulpine

obj/MINIVOBRIS_IMPLEMENTATION.o : src/MINIVOBRIS_IMPLEMENTATION.cpp
	@$(CC) -c -x c -Wno-error $(OPTFLAGS) $(INCLUDE) -fPIC $< -o $@
	@$(BUILD_FILE_VULPINE) $<

obj/%.o : src/%.cpp
	@$(call MKDIR,$(@D))
	@$(call MKDIR,$(dir .deps/$*))
	@$(CC) -c $(VDEPFLAGS) $(CPPFLAGS) -fPIC $(INCLUDE) $< -o $@ 
	@$(BUILD_FILE_VULPINE) $<


#************** GAME BUILDING **************#
GEXEC =
ifeq ($(OS),Windows_NT)
GEXECP = ..\$(BUILD_DIR)\$(GEXEC)
else
GEXECP = ../$(BUILD_DIR)/$(GEXEC)
endif

game_base_echo : 
	@echo " "
	@${BUILD_GAME} 


game : vulpine
game : LIBFLAGSG = $(LIBFLAGS) -lreactphysics3d
game : game_base_echo $(GOBJ)
	@$(LINKING_EXECUTABLE) $@
	@$(CC) $(GOBJ) $(LINKFLAGS) $(CPPFLAGS) $(LIBFLAGSG) -o $(GEXECP)
	@${GAME_READY}

obj/game/main.o : ../main.cpp
	@$(CC) -c $(GDEPFLAGS_MAIN) $(CPPFLAGS) -I../include -Wno-delete-non-virtual-dtor $(INCLUDE) $< -o $@
	@$(BUILD_FILE_GAME) $<

obj/game/%.o : ../src/%.cpp
	@$(call MKDIR,$(@D))
	@$(call MKDIR,$(dir .deps/$*))
	@$(CC) -c $(GDEPFLAGS) $(CPPFLAGS) $(INCLUDE) -I../include $< -o $@ 
	@$(BUILD_FILE_GAME) $<



#************** SECONDARY COMMANDS **************#
clean : 
ifeq ($(OS),Windows_NT)
	@del /s /f /q $(EXEC) obj\*.o obj\Flags\*.o .deps\*.d obj\game\*.o .deps\game\*.d $(VULPINE_LIB_PATH)
else
	@rm -f $(EXEC) obj/*.o obj/Flags/*.o obj/game/*.o .deps/*.d .deps/game/*.d $(VULPINE_LIB_PATH)
endif


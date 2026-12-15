# Mayhem fuzz harnesses for Play!: one libFuzzer target (and one -standalone reproducer) per parser,
# each linked against upstream's own PlayCore static library (Source/CMakeLists.txt). Configured by
# mayhem/build.sh; modelled on tools/NamcoSys147NANDTools/CMakeLists.txt.
cmake_minimum_required(VERSION 3.18)

set(CMAKE_MODULE_PATH
	${CMAKE_CURRENT_SOURCE_DIR}/../deps/Dependencies/cmake-modules
	${CMAKE_MODULE_PATH}
)
include(Header)

project(PlayMayhemFuzz C CXX)

if(NOT TARGET PlayCore)
	add_subdirectory(
		${CMAKE_CURRENT_SOURCE_DIR}/../Source/
		${CMAKE_CURRENT_BINARY_DIR}/Source
	)
endif()

# Extra compile flags for the vendored libchdr only (build.sh passes -fno-sanitize=shift-base when
# UBSan is on; see the comment there).
set(CHDR_EXTRA_FLAGS "" CACHE STRING "extra compile flags for the chdr-static target")
if(CHDR_EXTRA_FLAGS)
	separate_arguments(CHDR_EXTRA_FLAGS_LIST UNIX_COMMAND "${CHDR_EXTRA_FLAGS}")
	target_compile_options(chdr-static PRIVATE ${CHDR_EXTRA_FLAGS_LIST})
endif()

# Framework's LZARI decoder (deps/Framework/src/LzAri.cpp, used by the MAX save importer) is
# Okumura's LZARI.C with its globals moved into a CLzAri object that Decompress() puts on the stack.
# Decode() only fills text_buf[0, N-F) before reading back matches from the whole ring buffer, so the
# rest is uninitialized stack. In the original those were zeroed globals. In a libFuzzer process that
# stack holds whatever earlier inputs left there, so one MAX input's decompressed bytes (and its
# loop counts) depended on the inputs run before it: Mayhem's save-import run 2 stalled in seed-corpus
# loading on a seed that runs in 0.1 s on its own. Zero-initializing that one file's locals restores
# the original LZARI semantics and makes each input's result depend on that input only. ASan
# doesn't report uninitialized reads, so no check is lost.
set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/../deps/Framework/src/LzAri.cpp
	TARGET_DIRECTORY Framework PROPERTIES COMPILE_OPTIONS -ftrivial-auto-var-init=zero)

set(FUZZ_ENGINE "" CACHE STRING "libFuzzer link flag (-fsanitize=fuzzer)")
set(STANDALONE_MAIN_OBJ "" CACHE FILEPATH "pre-built LLVM StandaloneFuzzTargetMain object")
set(LSAN_OFF_OBJ "" CACHE FILEPATH "pre-built mayhem/lsan_off.cc object (__lsan_is_turned_off)")

set(FUZZERS
	fuzz_iso9660
	fuzz_chd
	fuzz_cso
	fuzz_isz
	fuzz_cue_mds
	fuzz_save_import
	fuzz_icon
	fuzz_elf
	fuzz_framedump
	fuzz_hdd
	fuzz_nand
	fuzz_psf
)

# The PSF container parser lives in tools/PsfPlayer (built only with -DBUILD_PSFPLAYER=ON, which also
# drags in the sound VM and unrar); the PSF target compiles just its two parser sources.
set(PSF_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../tools/PsfPlayer/Source)
set(fuzz_psf_EXTRA ${PSF_DIR}/PsfBase.cpp ${PSF_DIR}/PsfTags.cpp)

foreach(f ${FUZZERS})
	add_executable(${f} harnesses/${f}.cpp ${${f}_EXTRA} ${LSAN_OFF_OBJ})
	target_link_libraries(${f} PlayCore)
	target_link_options(${f} PRIVATE ${FUZZ_ENGINE})
	target_compile_definitions(${f} PRIVATE PLAY_FUZZ_LIBFUZZER)
	add_executable(${f}-standalone harnesses/${f}.cpp ${${f}_EXTRA} ${LSAN_OFF_OBJ} ${STANDALONE_MAIN_OBJ})
	target_link_libraries(${f}-standalone PlayCore)
	if(${f}_EXTRA)
		target_include_directories(${f} PRIVATE ${PSF_DIR})
		target_include_directories(${f}-standalone PRIVATE ${PSF_DIR})
	endif()
endforeach()

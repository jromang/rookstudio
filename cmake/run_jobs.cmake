# A build tool run with as many jobs as the build that runs it, never more: make for FFmpeg, ninja for dav1d
# (cmake/ffmpeg.cmake). Each is one step of the outer build, which knows nothing of the jobs it starts inside.
#
#   cmake -DTOOL=<make or ninja> -DDIR=<its build folder> [-DTARGET=<target>] -P run_jobs.cmake
#
# The jobs, in this order:
# - under make, its job server (MAKEFLAGS): make shares it, and ninja (1.13 and later) takes part in it;
# - CMAKE_BUILD_PARALLEL_LEVEL, as cmake --build reads it;
# - the -j of the ninja that runs this step, found among the processes above this one (ps), its default (the
#   processors and 2) when it has none;
# - else the processors.

if(NOT TOOL OR NOT DIR)
    message(FATAL_ERROR "run_jobs.cmake: TOOL and DIR are needed")
endif()

set(jobs "")
set(jobserver FALSE)
if("$ENV{MAKEFLAGS}" MATCHES "jobserver")
    set(jobserver TRUE)
elseif(NOT "$ENV{CMAKE_BUILD_PARALLEL_LEVEL}" STREQUAL "")
    set(jobs "$ENV{CMAKE_BUILD_PARALLEL_LEVEL}")
else()
    cmake_host_system_information(RESULT processors QUERY NUMBER_OF_LOGICAL_CORES)
    find_program(ps_program ps)
    if(ps_program)
        # This process's own number: the parent of the shell started here.
        execute_process(COMMAND sh -c "echo $PPID" OUTPUT_VARIABLE pid OUTPUT_STRIP_TRAILING_WHITESPACE)
        foreach(level RANGE 12)
            if(NOT pid MATCHES "^[0-9]+$" OR pid LESS_EQUAL 1)
                break()
            endif()
            execute_process(COMMAND ${ps_program} -o ppid= -o args= -p ${pid} OUTPUT_VARIABLE line
                            OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
            string(STRIP "${line}" line)
            if(NOT line MATCHES "^([0-9]+)[ \t]+(.*)$")
                break()
            endif()
            set(parent ${CMAKE_MATCH_1})
            set(args "${CMAKE_MATCH_2}")
            if(args MATCHES "^([^ ]*/)?ninja( |$)")
                if(args MATCHES " -j[ ]*([0-9]+)")
                    set(jobs ${CMAKE_MATCH_1})
                else()
                    math(EXPR jobs "${processors} + 2")
                endif()
                break()
            endif()
            set(pid ${parent})
        endforeach()
    endif()
    if(jobs STREQUAL "" OR jobs EQUAL 0)
        set(jobs ${processors})
    endif()
endif()

set(command ${TOOL} -C ${DIR})
if(NOT jobserver)
    list(APPEND command -j${jobs})
endif()
if(TARGET)
    list(APPEND command ${TARGET})
endif()
if(jobserver)
    message(STATUS "${TOOL} in ${DIR}, with the outer build's job server")
else()
    message(STATUS "${TOOL} in ${DIR}, ${jobs} jobs")
endif()
execute_process(COMMAND ${command} RESULT_VARIABLE result)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "${TOOL} failed in ${DIR} (${result})")
endif()

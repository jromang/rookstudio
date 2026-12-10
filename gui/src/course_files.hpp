#pragma once

// The courses built into the program (#130): the PGN files of gui/assets/courses, each embedded by
// cmake/embed_binary.cmake, and their list with their titles (FCG_COURSES in CMakeLists.txt), written at the
// configuration as generated/course_files.cpp. Their sources and licences are in gui/assets/ATTRIBUTION.md.

#include <cstddef>
#include <span>
#include <string_view>

namespace fcg::assets {

struct CourseFile {
    const char* id;     // the file's name without .pgn
    const char* title;  // as the Courses part lists it, in English
    const unsigned char* data;
    const std::size_t* size;
};

// In the list's order.
extern const CourseFile course_files[];
extern const std::size_t course_file_count;

[[nodiscard]] inline std::span<const CourseFile> courseFiles() { return {course_files, course_file_count}; }

}  // namespace fcg::assets

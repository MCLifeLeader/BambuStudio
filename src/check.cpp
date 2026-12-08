#include "StudioObjectClipboard.hpp"
#include <iostream>

namespace clipboard = Slic3r::GUI::StudioObjectClipboard;

int main(int argc, char** argv)
{
    if (argc != 2) return 2;
    std::string error;
    const std::vector<unsigned char> expected{0x50, 0x4b, 0, 0xff, 3, 0};
    const std::string action = argv[1];
    if (action == "write" && clipboard::write_bytes(expected, error)) return 0;
    if (action == "read") {
        std::vector<unsigned char> actual;
        if (clipboard::available() && clipboard::read_bytes(actual, error) && actual == expected) return 0;
    }
    if (action == "expect-text" && !clipboard::available()) return 0;
    std::cerr << action << " failed: " << error << '\n';
    return 1;
}

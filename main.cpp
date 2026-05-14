#include <filesystem>
#include <iostream>
#include <string>
#include "MediaScanner.h"

namespace fs = std::filesystem;

namespace
{
void printUsage(const char* programName)
{
    std::cout << "Usage: " << programName << " [path] [interval_seconds]\n"
              << "Defaults: path=$HOME, interval=60\n";
}
}

int main(int argc, char* argv[])
{
    try {
        if (argc > 1) {
            const std::string firstArg = argv[1];
            if (firstArg == "--help" || firstArg == "-h") {
                printUsage(argv[0]);
                return 0;
            }
        }

        fs::path scanPath = MediaScanner::getHomePath();
        int intervalSeconds = 60;

        if (argc >= 2) {
            scanPath = argv[1];
        }

        if (argc >= 3) {
            intervalSeconds = std::stoi(argv[2]);
        }

        MediaScanner scanner(scanPath, intervalSeconds);
        scanner.run();
    }
    catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << std::endl;
        printUsage(argv[0]);
        return 1;
    }

    return 0;
}

#include "test_support.h"

#include <array>
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {

using namespace battleships::tests;

/** @brief One named test suite and its registration entry point. */
struct Suite
{
    std::string_view name;
    void (*run)(Runner &);
};

// CTest and direct invocations share the same suite selector and runner.
constexpr std::array<Suite, 7> suites{{
    {"stage03", runStage03},
    {"stage04", runStage04},
    {"stage05", runStage05},
    {"stage07", runStage07},
    {"stage08", runStage08},
    {"stage09", runStage09},
    {"stage10", runStage10}
}};

/**
 * @brief Print usage and available suite names.
 * @param output Output stream used for help or error reporting.
 */
void usage(std::ostream &output)
{
    output << "Usage: battleships_regression_tests [--suite stage03|stage04|stage05|stage07|stage08|stage09|stage10]\n"
              "       battleships_regression_tests --list\n"
              "       battleships_regression_tests --help\n"
              "Without arguments, runs every regression suite.\n";
}

} // namespace

/**
 * @brief Execute all suites or one explicitly selected suite.
 * @param argc Number of command-line arguments.
 * @param argv Argument strings.
 * @return EXIT_SUCCESS only for valid successful test runs or help/list.
 *
 * Unrecognized options or suite names fail explicitly, preventing a bad
 * CTest command from appearing to pass by silently executing no cases.
 */
int main(int argc, char *argv[])
{
    std::string_view selected;
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        usage(std::cout);
        return EXIT_SUCCESS;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--list") {
        for (const auto &suite : suites) {
            std::cout << suite.name << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc != 1) {
        if (argc != 3 || std::string_view(argv[1]) != "--suite"
            || std::string_view(argv[2]).empty()) {
            usage(std::cerr);
            return EXIT_FAILURE;
        }
        selected = argv[2];
    }

    Runner runner;
    std::size_t count = 0;
    for (const auto &suite : suites) {
        if (selected.empty() || suite.name == selected) {
            ++count;
            suite.run(runner);
        }
    }

    if (count == 0) {
        std::cerr << "Unknown suite: " << selected << '\n';
        usage(std::cerr);
        return EXIT_FAILURE;
    }

    const Summary result = runner.summary();
    std::cout << "Regression summary: " << result.cases << " cases, "
              << result.failedCases << " failed cases, " << result.checks
              << " checks, " << result.failures << " failures\n";
    return result.failures == 0 && result.failedCases == 0 && result.cases != 0
        ? EXIT_SUCCESS : EXIT_FAILURE;
}

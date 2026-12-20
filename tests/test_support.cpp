#include "test_support.h"

#include <exception>
#include <iostream>
#include <stdexcept>

namespace battleships::tests {
namespace {

/** @brief Counters for the single case being executed on this thread. */
struct ActiveCase
{
    std::string_view name;
    std::size_t checks = 0;
    std::size_t failures = 0;
};

// All cases are sequential in this executable. The pointer is set only for
// the lifetime of runCase's local ActiveCase, never retained afterward.
ActiveCase *active = nullptr;
constexpr std::size_t kDiagnosticLimit = 20;

} // namespace

/*
 * Every evaluated expectation is counted. Failures contain the actual
 * source location and case name, not merely a global numerical total.
 */
void recordCheck(bool condition, std::string_view expression,
                 std::string_view file, int line)
{
    if (!active) {
        throw std::logic_error("Test assertion outside an active case");
    }
    ++active->checks;
    if (!condition) {
        ++active->failures;
        if (active->failures <= kDiagnosticLimit) {
            std::cerr << "[FAIL] " << active->name << " | " << file << ':' << line
                      << " | " << expression << '\n';
        }
    }
}

/*
 * Isolate the reporting of each test function, continue after failures or
 * exceptions and aggregate real counts. A test with no checks is a failure,
 * not an accidentally successful empty test.
 */
void Runner::runCase(std::string_view name, void (*test)())
{
    ActiveCase current{name};
    active = &current;
    try {
        test();
        if (current.checks == 0) {
            recordCheck(false, "test case must perform at least one check",
                        __FILE__, __LINE__);
        }
    } catch (const std::exception &error) {
        recordCheck(false, error.what(), __FILE__, __LINE__);
    } catch (...) {
        recordCheck(false, "unexpected non-standard exception", __FILE__, __LINE__);
    }
    active = nullptr;

    ++total_.cases;
    total_.checks += current.checks;
    total_.failures += current.failures;
    if (current.failures != 0) {
        ++total_.failedCases;
        if (current.failures > kDiagnosticLimit) {
            std::cerr << "  Additional diagnostics suppressed: "
                      << current.failures - kDiagnosticLimit << '\n';
        }
    }

    std::cout << (current.failures == 0 ? "[PASS] " : "[FAIL] ")
              << name << " | " << current.checks << " checks, "
              << current.failures << " failures\n" << std::flush;
}

/*
 * Return a value snapshot. Suite entry points cannot alter the runner's
 * counters directly.
 */
Summary Runner::summary() const noexcept
{
    return total_;
}

} // namespace battleships::tests

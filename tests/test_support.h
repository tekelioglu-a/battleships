#ifndef BATTLESHIPS_TEST_SUPPORT_H
#define BATTLESHIPS_TEST_SUPPORT_H

#include <cstddef>
#include <string_view>

namespace battleships::tests {

/** @brief Aggregate counters shared by all the regression suites. */
struct Summary
{
    std::size_t cases = 0;
    std::size_t failedCases = 0;
    std::size_t checks = 0;
    std::size_t failures = 0;
};

/**
 * @brief Run independent named test cases under a shared assertion reporter.
 *
 * The runner is intentionally synchronous. Its assertions are active even
 * when NDEBUG is defined, and one failed case cannot hide later cases.
 */
class Runner final
{
public:
    /**
     * @brief Run and report one test case.
     * @param name Stable human-readable test name.
     * @param test Test function with no arguments.
     */
    void runCase(std::string_view name, void (*test)());

    /**
     * @brief Read the complete result accumulated by this runner.
     * @return Snapshot of counters, including failed cases.
     */
    [[nodiscard]] Summary summary() const noexcept;

private:
    Summary total_{};
};

/**
 * @brief Record an always-enabled expectation within the current case.
 * @param condition Evaluated boolean expression.
 * @param expression Text of the tested expression.
 * @param file File containing the expectation.
 * @param line Line number containing the expectation.
 *
 * Capped diagnostic printing avoids millions of duplicate messages when a
 * property fails systematically. Every failure is still counted.
 */
void recordCheck(bool condition, std::string_view expression,
                 std::string_view file, int line);

/**
 * @brief Register and run the retained Stage 3 model regression groups.
 * @param runner Shared test runner.
 */
void runStage03(Runner &runner);

/**
 * @brief Register and run the retained Stage 4 game-rule groups.
 * @param runner Shared test runner.
 */
void runStage04(Runner &runner);

/**
 * @brief Register and run new exhaustive and model-based Stage 5 cases.
 * @param runner Shared test runner.
 */
void runStage05(Runner &runner);

/**
 * @brief Register Stage 7 placement-editing and automatic fleet regression.
 * @param runner Shared test runner.
 */
void runStage07(Runner &runner);

/** @brief Register Stage 8 random strategy and complete combat tests.
 * @param runner Shared test runner.
 */
void runStage08(Runner &runner);

/** @brief Register Stage 9 strategy correctness and comparative simulations.
 * @param runner Shared test runner.
 */
void runStage09(Runner &runner);

/** @brief Register Stage 10 placement-count model invariants and policy tests.
 * @param runner Shared test runner.
 */
void runStage10(Runner &runner);

} // namespace battleships::tests

// Variadic expressions support braced coordinates without macro comma issues.
// Neither CHECK nor REQUIRE is compiled away in a Release configuration.
#define CHECK(...) ::battleships::tests::recordCheck( \
    static_cast<bool>((__VA_ARGS__)), #__VA_ARGS__, __FILE__, __LINE__)

// Abort the current void function on a failed prerequisite; never dereference
// a missing optional merely to report additional test failures.
#define REQUIRE(...) do { const bool valid = static_cast<bool>((__VA_ARGS__)); \
    ::battleships::tests::recordCheck(valid, #__VA_ARGS__, __FILE__, __LINE__); \
    if (!valid) return; } while (false)

#endif // BATTLESHIPS_TEST_SUPPORT_H

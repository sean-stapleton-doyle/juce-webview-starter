#include <juce_gui_basics/juce_gui_basics.h>

//==============================================================================
// Runs the juce::UnitTest tests in one category, or every category when no
// argument is given. ctest runs one category per test (see CMakeLists.txt).
// Exits non-zero when a check fails or when the category has no tests, so a
// misspelt category can't pass by running nothing.
//==============================================================================
int main (int argc, char* argv[])
{
    const juce::ScopedJuceInitialiser_GUI juce;

    juce::UnitTestRunner runner;
    runner.setAssertOnFailure (false);

    if (argc > 1)
        runner.runTestsInCategory (argv[1]);
    else
        runner.runAllTests();

    int failures = 0;

    for (int i = 0; i < runner.getNumResults(); ++i)
        failures += runner.getResult (i)->failures;

    if (runner.getNumResults() == 0)
    {
        std::cerr << "No tests in category " << (argc > 1 ? argv[1] : "(all)") << "\n";
        return 1;
    }

    return failures == 0 ? 0 : 1;
}

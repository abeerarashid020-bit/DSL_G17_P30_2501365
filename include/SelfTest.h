#ifndef SELF_TEST_H
#define SELF_TEST_H

#include <string>

// Built-in test suite (menu option 12). It uses its own Inventory object,
// so the real warehouse data is never touched. Every test prints the
// expected and the actual result and PASS / FAIL.
class SelfTest {
public:
    explicit SelfTest(const std::string& dataFolder) : folder(dataFolder), passed(0), failed(0) {}
    bool runAll();   // returns true when every test passed

private:
    std::string folder;
    int passed, failed;

    void check(const std::string& id, const std::string& name, const std::string& expected,
               const std::string& actual);

    void businessTests();
    void structureTests();
};

#endif

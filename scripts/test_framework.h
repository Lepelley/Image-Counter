#pragma once
// ============================================================================
// Mini framework de tests (aucune dependance externe)
// Usage :
//   TEST(nom_du_test) { CHECK(cond); CHECK_EQ(a, b); }
// Les tests s'enregistrent automatiquement au demarrage du programme.
// ============================================================================

#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <string>
#include <vector>
#include <functional>

namespace testing {

struct TestCase {
    const char* name;
    const char* file;
    std::function<void()> fn;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

inline int& failureCount() {
    static int count = 0;
    return count;
}

inline bool& skipped() {
    static bool s = false;
    return s;
}

struct Registrar {
    Registrar(const char* name, const char* file, std::function<void()> fn) {
        registry().push_back({name, file, std::move(fn)});
    }
};

inline void reportFailure(const char* file, int line, const std::string& msg) {
    std::printf("      FAIL %s:%d\n           %s\n", file, line, msg.c_str());
    failureCount()++;
}

// Conversion generique en texte pour les messages d'erreur
template <typename T>
inline std::string toText(const T& v) {
    return std::to_string(v);
}
inline std::string toText(const std::string& v) { return v; }
inline std::string toText(const char* v) { return v ? v : "(null)"; }
inline std::string toText(bool v) { return v ? "true" : "false"; }

int runAll(int argc, char** argv);

} // namespace testing

#define TEST(name)                                                            \
    static void test_##name();                                                \
    static ::testing::Registrar registrar_##name(#name, __FILE__,             \
                                                 test_##name);                \
    static void test_##name()

#define CHECK(cond)                                                           \
    do {                                                                      \
        if (!(cond)) {                                                        \
            ::testing::reportFailure(__FILE__, __LINE__,                      \
                                     std::string("CHECK(") + #cond + ")");    \
        }                                                                     \
    } while (0)

#define CHECK_EQ(a, b)                                                        \
    do {                                                                      \
        auto _va = (a);                                                       \
        auto _vb = (b);                                                       \
        if (!(_va == _vb)) {                                                  \
            ::testing::reportFailure(                                         \
                __FILE__, __LINE__,                                           \
                std::string(#a " == " #b " -> ") + ::testing::toText(_va) +   \
                    " != " + ::testing::toText(_vb));                         \
        }                                                                     \
    } while (0)

#define CHECK_NEAR(a, b, tol)                                                 \
    do {                                                                      \
        double _va = static_cast<double>(a);                                  \
        double _vb = static_cast<double>(b);                                  \
        if (std::fabs(_va - _vb) > (tol)) {                                   \
            ::testing::reportFailure(                                         \
                __FILE__, __LINE__,                                           \
                std::string(#a " ~= " #b " -> ") + std::to_string(_va) +      \
                    " vs " + std::to_string(_vb));                            \
        }                                                                     \
    } while (0)

#define CHECK_GT(a, b)                                                        \
    do {                                                                      \
        auto _va = (a);                                                       \
        auto _vb = (b);                                                       \
        if (!(_va > _vb)) {                                                   \
            ::testing::reportFailure(                                         \
                __FILE__, __LINE__,                                           \
                std::string(#a " > " #b " -> ") + ::testing::toText(_va) +    \
                    " <= " + ::testing::toText(_vb));                         \
        }                                                                     \
    } while (0)

#define CHECK_LT(a, b)                                                        \
    do {                                                                      \
        auto _va = (a);                                                       \
        auto _vb = (b);                                                       \
        if (!(_va < _vb)) {                                                   \
            ::testing::reportFailure(                                         \
                __FILE__, __LINE__,                                           \
                std::string(#a " < " #b " -> ") + ::testing::toText(_va) +    \
                    " >= " + ::testing::toText(_vb));                         \
        }                                                                     \
    } while (0)

// Ignorer un test (environnement sans session graphique par ex.)
#define SKIP(reason)                                                          \
    do {                                                                      \
        std::printf("      SKIP : %s\n", reason);                             \
        ::testing::skipped() = true;                                          \
        return;                                                               \
    } while (0)

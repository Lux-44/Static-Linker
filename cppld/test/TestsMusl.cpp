#include "gtest/gtest.h"
//---------------------------------------------------------------------------
/// Tests that utilize input files from test-files as input for musl-gcc
//---------------------------------------------------------------------------
// Test versions for execution on the ci pipeline
//---------------------------------------------------------------------------
TEST(Musl, Hello_Korrektor) {
    int ret{std::system("musl-gcc -B ../ci_cppld -static -o a.out ../cppld/test/test-files/testHW.cpp && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Musl, TLS1) {
    int ret{std::system("musl-gcc -B ../ci_cppld -static -o a.out ../cppld/test/test-files/testTLS1.cpp && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Musl, TLS2) {
    int ret{std::system("musl-gcc -B ../ci_cppld -static -o a.out ../cppld/test/test-files/testTLS2.cpp && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
// Makes no semantic sense, it just uses a lot of symbols from the standard library
TEST(Musl, Std_Lib_Mix) {
    int ret{std::system("musl-gcc -B ../ci_cppld -static -o a.out ../cppld/test/test-files/main1.c && ./a.out 4")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
// Test versions for local execution
//---------------------------------------------------------------------------
/*TEST(Musl, Hello_Korrektor) {
    int ret{std::system("musl-gcc -B ../test -static -o a.out test-files/testHW.cpp && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Musl, TLS1) {
    int ret{std::system("musl-gcc -B ../test -static -o a.out test-files/testTLS1.cpp && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Musl, TLS2) {
    int ret{std::system("musl-gcc -B ../test -static -o a.out test-files/testTLS2.cpp && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
// Makes no semantic sense, it just uses a lot of symbols from the standard library
TEST(Musl, Std_Lib_Mix) {
    int ret{std::system("musl-gcc -B ../test -static -o a.out test-files/main1.c && ./a.out 4")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}*/
//---------------------------------------------------------------------------
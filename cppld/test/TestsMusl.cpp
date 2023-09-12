#include "gtest/gtest.h"
//---------------------------------------------------------------------------
TEST(Musl, Hello_Korrektor) {
    int ret{std::system("musl-gcc -B ../ci_cppld -static -o a.out ../cppld/test/test-files/testHW.cpp && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Musl, TLS) {
    int ret{std::system("musl-gcc -B ../ci_cppld -static -o a.out ../cppld/test/test-files/testThreads.cpp && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------

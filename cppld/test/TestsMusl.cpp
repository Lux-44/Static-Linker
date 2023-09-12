#include "gtest/gtest.h"
//---------------------------------------------------------------------------
TEST(Musl, Hello) {
    int ret{std::system("musl-gcc -B ../cppld/test/ -static -o a.out ../cppld/test/test-files/testHW.cpp && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------

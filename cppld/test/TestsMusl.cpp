#include "gtest/gtest.h"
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

TEST(Musl, RB) {
    int ret{std::system("musl-gcc -B ../test -static -o a.out test-files/rbtree.c test-files/main.c test-files/cfs.c test-files/utility.c && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
TEST(Musl, Spooler) {
    int ret{std::system("musl-gcc -B ../test -static -o a.out test-files/spooler.c test-files/jukebox.c test-files/requester.c test-files/songs.c && ./a.out -help")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}*/
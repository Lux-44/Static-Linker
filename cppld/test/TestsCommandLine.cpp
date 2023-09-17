#include "gtest/gtest.h"
//---------------------------------------------------------------------------
/// Tests that target specific behaviors of the command line parser
//---------------------------------------------------------------------------
// Version for local execution with local paths
/*TEST(CommandLine, Dynamic) {
    std::system("echo '.global _start; .section .text; _start: xor %edi, %edi; mov $60, %eax; syscall' | as -o a.o");
    std::system("echo \"shared object\" > test-files/liba.so");
    std::system("ar rc test-files/liba.a a.o");
    int ret{std::system("! ./ld a.o -l a -L test-files/")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("! ./ld  --push-state -dn --pop-state a.o -l a -L test-files/");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("./ld a.o -dn -l a -L test-files/ && ./a.out");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("./ld a.o -dn -l a -dy -L test-files/ && ./a.out");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("./ld a.o -dn --push-state -dy --pop-state -l a -L test-files/ && ./a.out");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}*/
//---------------------------------------------------------------------------
// Version for execution on the gitlab ci pipeline
/*TEST(CommandLine, Dynamic) {
    std::system("echo '.global _start; .section .text; _start: xor %edi, %edi; mov $60, %eax; syscall' | as -o a.o");
    std::system("echo \"shared object\" > ../cppld/test/test-files/liba.so");
    std::system("ar rc ../cppld/test/test-files/liba.a a.o");
    int ret{std::system("! ./ld a.o -l a -L ../cppld/test/test-files/")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("! ./ld  --push-state -dn --pop-state a.o -l a -L ../cppld/test/test-files/");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("./ld a.o -dn -l a -L ../cppld/test/test-files/ && ./a.out");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("./ld a.o -dn -l a -dy -L ../cppld/test/test-files/ && ./a.out");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("./ld a.o -dn --push-state -dy --pop-state -l a -L ../cppld/test/test-files/ && ./a.out");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}*/
TEST(CommandLine, Dynamic) {
    std::system("echo '.global _start; .section .text; _start: xor %edi, %edi; mov $60, %eax; syscall' | as -o a.o");
    std::system("mkdir temp");
    std::system("echo \"shared object\" > temp/liba.so");
    std::system("ar rc temp/liba.a a.o");
    int ret{std::system("! ./ld a.o -l a -L temp/")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("! ./ld  --push-state -dn --pop-state a.o -l a -L temp/");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("./ld a.o -dn -l a -L temp/ && ./a.out");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("./ld a.o -dn -l a -dy -L temp/ && ./a.out");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("./ld a.o -dn --push-state -dy --pop-state -l a -L temp/ && ./a.out");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(CommandLine, Invalid) {
    int ret{std::system("! ./ld -z invalid")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("! ./ld --build-id=invalid");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("! ./ld -z");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("! ./ld -L");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("! ./ld -l");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("! ./ld --dynamic-linker");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("! ./ld -o");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("! ./ld -e");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(CommandLine, Entry_Symbol_Specified) {
    std::system("echo '.global meow; .section .text; meow: mov $60,%eax; syscall' | as -o a.o");
    int ret{std::system("./ld a.o -e meow && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------

#include "gtest/gtest.h"
//---------------------------------------------------------------------------
TEST(Basic, Simple) {
    std::system("echo '.global _start; .section .text; _start: call exit' | as -o a.o");
    std::system("echo '.global exit; .section .text; exit: mov $60,%eax; syscall' | as -o b.o");
    int ret{std::system("./ld a.o b.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Global_Symbol_Undefined) {
    std::system("echo '.global _start; .extern sym; .section .text; _start: movabsq $sym, %rax; setz %dil; mov $60,%eax; syscall' | as -o a.o");
    int ret{std::system("! ./ld a.o")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Weak_Symbol_Undefined) {
    std::system("echo '.global _start; .weak weaksym; .section .text; _start: movabsq $weaksym, %rax; setz %dil; mov $60,%eax; syscall' | as -o a.o");
    int ret{std::system("./ld a.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Weak_Symbol_Single_Weak_Definition) {
    std::system("echo '.global _start; .weak weaksym; .section .text; _start: movq (weaksym), %rax; cmp $1, %rax; setne %dil; mov $60,%eax; syscall' | as -o a.o");
    std::system("echo '.weak weaksym; .section .rodata; weaksym: .8byte 1' | as -o b.o");
    int ret{std::system("./ld a.o b.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Weak_Symbol_Overriding_Global_Definition) {
    std::system("echo '.global _start; .weak weaksym; .section .text; _start: movq (weaksym), %rax; cmp $2, %rax; setne %dil; mov $60,%eax; syscall' | as -o a.o");
    std::system("echo '.weak weaksym; .section .rodata; weaksym: .8byte 1' | as -o b.o");
    std::system("echo '.global weaksym; .section .rodata; weaksym: .8byte 2' | as -o c.o");
    int ret{std::system("./ld a.o b.o c.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("./ld a.o c.o b.o && ./a.out");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("./ld a.o c.o && ./a.out");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("./ld a.o b.o && ! ./a.out");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Multiple_Weak_Symbol_Definitions) {
    std::system("echo '.global _start; .section .text; _start: movq (weaksym), %rax; cmp $2, %rax; setne %dil; mov $60,%eax; syscall' | as -o a.o");
    std::system("echo '.weak weaksym; .section .rodata; weaksym: .8byte 1' | as -o b.o");
    std::system("echo '.weak weaksym; .section .rodata; weaksym: .8byte 2' | as -o c.o");
    int ret{std::system("./ld a.o b.o c.o && ! ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("./ld a.o c.o b.o && ./a.out");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("./ld a.o b.o && ! ./a.out");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("./ld a.o c.o && ./a.out");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("! ./ld a.o");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Section_Renaming_Merging) {
    std::system("echo '.global _start; .section .text.xxx; _start: mov $60,%eax; syscall' | as -o a.o");
    int ret{std::system("./ld a.o")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("readelf -SW a.out | grep -E ' \\.text[^ ]'");
    EXPECT_EQ(WEXITSTATUS(ret), 1);
    ret = std::system("[ $(readelf -SW a.out | grep ' \\.text' | wc -l) = 1 ]");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Extraction_Order_of_Archives) {
    std::system("echo '.global _start; .section .text; _start: call exit' | as -o a.o");
    std::system("echo '.global exit; .section .text; exit: mov $60,%eax; syscall' | as -o b.o");
    std::system("echo '.global exit; .section .text; exit: mov $1,%edi; mov $60,%eax; syscall' | as -o c.o");
    std::system("ar rc b.a b.o");
    int ret{std::system("./ld a.o b.a && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("! ./ld a.o b.a c.o");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("./ld a.o c.o b.a && ! ./a.out");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Entry_Symbol_Specified) {
    std::system("echo '.global meow; .section .text; meow: mov $60,%eax; syscall' | as -o a.o");
    // Should link without error
    int ret{std::system("./ld a.o -e meow && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    // Cannot find entry symbol
    ret = std::system("! ./ld a.o");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Multiple_Weak_Symbols) {
    std::system("echo '.global _start; .section .text; _start: xor %eax, %eax; xor %edi, %edi; movb (weaksym), %al;  movb (othersym), %dl; cmp %dl, %al; setne %dil; call globsym' | as -o a.o");
    std::system("echo '.global globsym; .section .text; globsym: mov $60,%eax; syscall' | as -o b.o");
    std::system("echo '.weak othersym; .weak weaksym; .global meow; .section .text; othersym: .8byte 0x42; weaksym: .8byte 0x42424242; meow: .8byte 0x4' | as -o c.o");
    int ret{std::system("./ld a.o b.o c.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Global_Symbol_Undef_Unref) {
    std::system("echo '.global _start; .section .text; _start: xor %eax, %eax; xor %edi, %edi; movb (weaksym), %al;  movq (othersym), %rdx; cmp %dl, %al; setne %dil; call globsym' | as -o a.o");
    std::system("echo '.global globsym; .section .text; globsym: mov $60,%eax; syscall' | as -o b.o");
    std::system("echo '.global undef; .weak othersym; .weak weaksym; .global meow; .section .text; othersym: .8byte 0x42; weaksym: .8byte 0x42424242; meow: .8byte 0x4' | as -o c.o");
    int ret{std::system("./ld a.o b.o c.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Multiple_Symobls_Sections_Relocations) {
    std::system("echo '.global _start; .section .text; _start: xor %eax, %eax; xor %edi, %edi; movb (weaksym), %al;  movq (othersym), %rdx; cmp %dl, %al; setz %dil; cmp $0, %dil; jnz more; call globsym' | as -o a.o");
    std::system("echo '.global globsym; .section .text; globsym: mov $1, %edi; mov $60,%eax; syscall' | as -o b.o");
    std::system("echo '.weak othersym; .weak weaksym; .global meow; .global more; .section .rodata; othersym: .8byte 0x42; .section .text; weaksym: .8byte 0x42424242; meow: .8byte 0x4; more: xor %eax, %eax; xor %edi, %edi; call otherglob' | as -o c.o");
    std::system("echo '.weak weaksym; .global otherglob; .section .text; weaksym: weaksym: .8byte 0x177013; otherglob: mov $60,%eax; syscall' | as -o d.o");
    int ret{std::system("./ld a.o b.o c.o d.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("./ld a.o b.o d.o c.o && ! ./a.out");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
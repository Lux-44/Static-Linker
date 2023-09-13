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
TEST(Basic, Invalid_Arguments) {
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
TEST(Basic, Multiple_Relocations) {
    std::system("echo '.global _start; .section .text; _start: mov (sym0), %eax; mov (sym0), %edi; add (sym1), %edi; add (sym2), %edi; add (sym3), %edi; add (sym1), %edi; cmp $7, %edi; je func' | as -o a.o");
    std::system("echo '.global sym0; .global sym1; .global sym2; .global sym3; .global func2; .section .data; sym0: .8byte 0x0; sym1: .8byte 0x1; .section .text; func2: mov $0, %edi; ret; sym2: .8byte 0x2; sym3: .8byte 0x3' | as -o b.o");
    std::system("echo '.global func; .global func2; .section .text; func: call func2; mov $60,%eax; call func2; syscall' | as -o c.o");
    int ret{std::system("./ld a.o b.o c.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Archive_Search) {
    std::system("echo '.global _start; .section .text; _start: mov (symc0), %edx;  mov (symf1), %edx; call func; xor %edi, %edi; mov $60, %eax; syscall' | as -o a.o");
    std::system("echo '.global symb0; .section .text; symb0: .8byte 0x40' | as -o b.o");
    std::system("echo '.global symc0; .global symc1; .section .rodata; symc0: .8byte 0x40; symc1: .8byte 0x40' | as -o c.o");
    std::system("echo '.global symd0; .section .rodata; symd0: .8byte 0x40' | as -o d.o");
    std::system("echo '.global syme0; .section .rodata; syme0: .8byte 0x40' | as -o e.o");
    std::system("echo '.global symf0; .global symf1; .section .rodata; symf0: .8byte 0x40; symf1: .8byte 0x40' | as -o f.o");
    std::system("echo '.global func; .section .text; func: mov (symd0), %edx;  mov (syme0), %edx; mov (symb0), %edx; ret' | as -o g.o");
    std::system("ar rc zero.a b.o");
    std::system("ar rc one.a c.o d.o");
    std::system("ar rc two.a e.o f.o");
    int ret{std::system("./ld a.o zero.a one.a two.a g.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("! ./ld a.o one.a two.a g.o");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Mixed_Recursion) {
    std::system("echo '.global _start; .global _exit; .section .text; _start: mov $1000, %edi; call func2; _exit: mov $60,%eax; syscall' | as -o a.o");
    std::system("echo '.global sym3; .global func2; .section .data; sym3: .8byte 0x3; .section .text; func2: mov (sym3), %eax; dec %edi; mov %eax, (sym3); cmp $0, %edi; jne func2; call _exit' | as -o b.o");
    int ret{std::system("./ld a.o b.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Mixed_Stack) {
    std::system("echo '.global _start; .global func; .global sym; .section .rodata; sym: .8byte 0x40; .section .text; _start: call func; mov $0, %edi; mov $60,%eax; syscall; func: pushq %rbp; movq %rsp, %rbp; subq (sym), %rsp; movq %rbp, %rsp; popq %rbp; ret' | as -o a.o");
    int ret{std::system("./ld a.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Mixed_Circ) {
    std::system("echo '.intel_syntax noprefix; .global _start; .section .text; _start: pxor xmm0, xmm0; mulsd xmm0, QWORD PTR magic[rip]; mov edi, 0; mov eax, 60; syscall' | as -o a.o");
    std::system("echo '.intel_syntax noprefix; .global magic; .section .text; magic: .double 6.283185307179586' | as -o b.o");
    int ret{std::system("./ld a.o b.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
/*TEST(Basic, Consecutive_Relocations) {
    std::system("echo '.intel_syntax noprefix; .global _start; .section .text; _start: lea rdi, str1; lea rsi,str2;  movsq [rdi+1], [rsi+1]; mov edi, 0; mov eax, 60; syscall' | as -o a.o");
    std::system("echo '.global str1; .global str2; .section .data; str1: .string \"str1str1str1str1\"; str2: .string \"str2str2str2str2\"' | as -o b.o");
    int ret{std::system("./ld a.o b.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}*/
//---------------------------------------------------------------------------
TEST(Basic, BSS1) {
    std::system("echo '.global _start; .section .text; _start: movq (globsym), %rdi; movq (othersym), %rax; syscall' | as -o a.o");
    std::system("echo '.global globsym; .section .bss; globsym: .8byte 0x0;' | as -o b.o");
    std::system("echo '.global othersym; .section .data; othersym: .8byte 60;' | as -o c.o");

    int ret{std::system("./ld a.o b.o c.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, BSS2) {
    std::system("echo '.global _start; .section .text; _start: movq (globsym0), %rdi; movq (othersym), %rax; movq (globsym1), %rsi; movq (globsym2), %r12; movq (globsym3), %r13; syscall' | as -o a.o");
    std::system("echo '.global globsym0; .global globsym1; .global globsym2; .global globsym3; .section .bss; globsym0: .8byte 0x0; globsym1: .8byte 0x0; globsym3: .8byte 0x0;globsym2: .8byte 0x0;' | as -o b.o");
    std::system("echo '.global othersym; .section .data; othersym: .8byte 60;' | as -o c.o");
    int ret{std::system("./ld a.o b.o c.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
#include "gtest/gtest.h"
//---------------------------------------------------------------------------
/// Tests that verify the general functionality of the linker with some simple input programs
//---------------------------------------------------------------------------
TEST(Mixed, Symbols_Sections_Relocations1) {
    std::system("echo '.global _start; .section .text; _start: mov (sym0), %eax; mov (sym0), %edi; add (sym1), %edi; add (sym2), %edi; add (sym3), %edi; add (sym1), %edi; cmp $7, %edi; je func' | as -o a.o");
    std::system("echo '.global sym0; .global sym1; .global sym2; .global sym3; .global func2; .section .data; sym0: .8byte 0x0; sym1: .8byte 0x1; .section .text; func2: mov $0, %edi; ret; sym2: .8byte 0x2; sym3: .8byte 0x3' | as -o b.o");
    std::system("echo '.global func; .global func2; .section .text; func: call func2; mov $60,%eax; call func2; syscall' | as -o c.o");
    int ret{std::system("./ld a.o b.o c.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Mixed, Symbols_Sections_Relocations2) {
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
TEST(Mixed, Recursion) {
    std::system("echo '.global _start; .global _exit; .section .text; _start: mov $1000, %edi; call func2; _exit: mov $60,%eax; syscall' | as -o a.o");
    std::system("echo '.global sym3; .global func2; .section .data; sym3: .8byte 0x3; .section .text; func2: mov (sym3), %eax; dec %edi; mov %eax, (sym3); cmp $0, %edi; jne func2; call _exit' | as -o b.o");
    int ret{std::system("./ld a.o b.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Mixed, Strlen) {
    std::system("echo '.intel_syntax noprefix; .global _start; .section .text; _start: lea rdi,[sym0]; call strlen; cmp rax,4; jnz exit; lea rdi,[sym1]; call strlen; cmp rax,3; jnz exit; lea rdi,[sym2]; call strlen; cmp rax,7; jnz exit; mov rdi,0; exit: mov eax, 60; syscall' | as -o a.o");
    std::system("echo '.intel_syntax noprefix; .global strlen; .section .text; strlen: mov rax, rdi; cmp byte ptr [rdi], 0; je .Lend; .Loop: inc rax; cmp byte ptr [rax], 0; jne .Loop; .Lend: sub rax, rdi; ret' | as -o b.o");
    std::system("echo '.global sym0; .global sym1; .section .data; sym0: .string \"meow\"; sym1: .string \"elf\";'| as -o c.o");
    std::system("echo '.global sym2; .section .data; sym2: .string \"archive\"'| as -o d.o");
    int ret{std::system("./ld a.o b.o c.o d.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Mixed, Stack) {
    std::system("echo '.global _start; .global func; .global sym; .section .rodata; sym: .8byte 0x40; .section .text; _start: call func; mov $0, %edi; mov $60,%eax; syscall; func: pushq %rbp; movq %rsp, %rbp; subq (sym), %rsp; movq %rbp, %rsp; popq %rbp; ret' | as -o a.o");
    int ret{std::system("./ld a.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------

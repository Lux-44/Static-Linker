#include "gtest/gtest.h"
//---------------------------------------------------------------------------
/// Tests that target specific behaviors of the linker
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
    ret = std::system("! readelf -SW a.out | grep -E ' \\.text[^ ]'");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("[ $(readelf -SW a.out | grep ' \\.text' | wc -l) = 1 ]");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Section_Renamig_Merging2) {
    std::system("echo '.intel_syntax noprefix; .global _start; .section .text; _start: mov rsi, sym0; mov rax, sym1; cmp rax, rsi; setne dil; mov eax, 60; syscall' | as -o a.o");
    std::system("echo '.global sym0; .section .dummyrodata,\"aG\",@progbits,\"name\"; sym0: .8byte 0x1' | as -o b.o");
    std::system("echo '.weak sym1; .section .dummyrodata,\"a\",@progbits; sym1: .8byte 0x1' | as -o c.o");
    int ret{std::system("./ld a.o b.o c.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("[ $(readelf -SW a.out | grep ' \\.dummyrodata' | wc -l) = 1 ]");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Section_Renamig_Merging3) {
    std::system("echo '.intel_syntax noprefix; .global _start; .section .text; _start: mov rsi, sym0; mov rax, sym1; cmp rax, rsi; setne dil; mov eax, 60; syscall' | as -o a.o");
    std::system("echo '.global sym0; .section .dummyrodata,\"aw\",@progbits; sym0: .8byte 0x1' | as -o b.o");
    std::system("echo '.weak sym1; .section .dummyrodata,\"ax\",@progbits; sym1: .8byte 0x1' | as -o c.o");
    int ret{std::system("! ./ld a.o b.o c.o")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Section_Renamig_Merging4) {
    std::system("echo '.intel_syntax noprefix; .global _start; .section .text; _start: mov rsi, sym0; mov rax, sym1; cmp rax, rsi; setne dil; mov eax, 60; syscall' | as -o a.o");
    std::system("echo '.global sym0; .section .dummyrodata,\"a\",@progbits; sym0: .8byte 0x1' | as -o b.o");
    std::system("echo '.weak sym1; .section .dummyrodata,\"aM\",@progbits,8; sym1: .8byte 0x1' | as -o c.o");
    int ret{std::system("./ld a.o b.o c.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Section_Renaming_Merging5) {
    std::system("echo '.global _start; .global func0;.global func1; .section .text.xxx,\"ax\",@progbits; _start: mov $60,%eax; syscall; .section .textlol,\"ax\",@progbits; func0: mov $60,%eax; syscall; .section .textadvendture,\"ax\",@progbits; func1: mov $60,%eax; syscall' | as -o a.o");
    int ret{std::system("./ld a.o")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
    ret = std::system("! readelf -SW a.out | grep -E ' \\.text[^ ]'");
    EXPECT_EQ(WEXITSTATUS(ret), 0);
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
TEST(Basic, Nobits1) {
    std::system("echo '.global _start; .section .text; _start: movq (globsym), %rdi; movq (othersym), %rax; syscall' | as -o a.o");
    std::system("echo '.global globsym; .section .bss; globsym: .8byte 0x0;' | as -o b.o");
    std::system("echo '.global othersym; .section .data; othersym: .8byte 60;' | as -o c.o");
    int ret{std::system("./ld a.o b.o c.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Nobits2) {
    std::system("echo '.global _start; .section .text; _start: movq (globsym0), %rdi; movq (othersym), %rax; movq (globsym1), %rsi; movq (globsym2), %r12; movq (globsym3), %r13; syscall' | as -o a.o");
    std::system("echo '.global globsym0; .global globsym1; .global globsym2; .global globsym3; .section .bss; globsym0: .8byte 0x0; globsym1: .8byte 0x0; globsym3: .8byte 0x0;globsym2: .8byte 0x0;' | as -o b.o");
    std::system("echo '.global othersym; .section .data; othersym: .8byte 60;' | as -o c.o");
    int ret{std::system("./ld a.o b.o c.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Rodata_Merge1) {
    std::system("echo '.intel_syntax noprefix; .global _start; .section .text; _start: lea rsi, [sym0]; lea rax, [sym1]; cmp rax, rsi; setne dil; mov eax, 60; syscall' | as -o a.o");
    std::system("echo '.global sym0; .section .dummyrodata,\"aM\",@progbits,8; sym0: .8byte 0x1' | as -o b.o");
    std::system("echo '.weak sym1; .section .dummyrodata,\"aM\",@progbits,8; sym1: .8byte 0x1' | as -o c.o");
    int ret{std::system("./ld a.o b.o c.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Rodata_Merge2) {
    std::system("echo '.intel_syntax noprefix; .global _start; .section .text; _start: lea rsi, [sym0]; lea rax, [sym3]; cmp rax, rsi; jnz fls;lea rsi, [sym0]; lea rax, [sym5]; cmp rax, rsi; jnz fls; lea rsi, [sym1]; lea rax, [sym4]; cmp rax, rsi; jnz fls; lea rsi, [sym2]; lea rax, [sym6]; cmp rax, rsi; jnz fls; mov edi,0; mov eax, 60; syscall; fls: mov edi,1; mov eax, 60; syscall' | as -o a.o");
    std::system("echo '.global sym0; .section .dummyrodata,\"aM\",@progbits,8; sym0: .8byte 0x1' | as -o b.o");
    std::system("echo '.global sym1; .section .dummyrodata,\"aM\",@progbits,4; sym1: .4byte 0x1' | as -o c.o");
    std::system("echo '.global sym2; .section .dummyrodata,\"aM\",@progbits,2; sym2: .2byte 0x2' | as -o d.o");
    std::system("echo '.global sym3; .section .dummyrodata,\"aM\",@progbits,8; sym3: .8byte 0x1' | as -o e.o");
    std::system("echo '.global sym4; .section .dummyrodata,\"aM\",@progbits,4; sym4: .4byte 0x1' | as -o f.o");
    std::system("echo '.global sym5; .section .dummyrodata,\"aM\",@progbits,8; sym5: .8byte 0x1' | as -o g.o");
    std::system("echo '.weak sym6; .section .dummyrodata,\"aM\",@progbits,2; sym6: .2byte 0x1' | as -o i.o");
    std::system("echo '.global sym6; .section .dummyrodata,\"aM\",@progbits,2; sym6: .2byte 0x2' | as -o h.o");
    int ret{std::system("./ld a.o b.o c.o d.o e.o f.o g.o h.o i.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Strings_Merge) {
    std::system("echo '.intel_syntax noprefix; .global _start; .section .text; _start: lea rsi, [sym0]; lea rax, [sym1]; cmp rax, rsi; setne dil; mov eax, 60; syscall' | as -o a.o");
    std::system("echo '.global sym0; .section .dummyrodata,\"aMS\",@progbits,1; sym0: .string \"meow\"' | as -o b.o");
    std::system("echo '.weak sym1; .section .dummyrodata,\"aMS\",@progbits,1; sym1: .string \"meow\"' | as -o c.o");
    int ret{std::system("./ld a.o b.o c.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, No_Syms_Obj) {
    std::system("echo '.intel_syntax noprefix; .global _start; .section .text; _start: xor edi,edi; mov eax, 60; syscall' | as -o a.o");
    std::system("echo '.section .text' | as -o b.o");
    int ret{std::system("./ld a.o b.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, No_Syms_ArObj) {
    std::system("echo '.intel_syntax noprefix; .global _start; .section .text; _start: xor edi,edi; mov eax, 60; syscall' | as -o a.o");
    std::system("echo '.section .text' | as -o b.o");
    std::system("ar rc nosymlib.a b.o");
    int ret{std::system("./ld a.o nosymlib.a && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Invalid_Ar1) {
    std::system("echo '.intel_syntax noprefix; .global _start; .section .text; _start: xor edi,edi; mov eax, 60; syscall' | as -o a.o");
    std::system("echo \"invalid archive\" > nonlib.a");
    int ret{std::system("! ./ld a.o nonlib.a")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Invalid_Ar2) {
    std::system("echo '.intel_syntax noprefix; .global _start; .section .text; _start: xor edi,edi; mov eax, 60; syscall' | as -o a.o");
    std::system("echo \"!<arch>\n I'mnotaheader\\`\n elvesdon'texist\" > nonlib.a");
    int ret{std::system("! ./ld a.o nonlib.a")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Invalid_Ar3) {
    std::system("echo '.intel_syntax noprefix; .global _start; .section .text; _start: lea rsi, [sym0]; xor edi,edi; mov eax, 60; syscall' | as -o a.o");
    std::system("echo \"elf\" > b.o");
    std::system("echo '.global sym0; .section .text; sym0: .8byte 0x40' | as -o c.o");
    std::system("ar rc inv3lib.a c.o b.o");
    int ret{std::system("./ld a.o inv3lib.a && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Invalid_Ar4) {
    std::system("echo '.intel_syntax noprefix; .global _start; .section .text; _start: lea rsi, [sym0]; xor edi,edi; mov eax, 60; syscall' | as -o a.o");
    std::system("echo '.global sym0; .section .text; sym0: .8byte 0x40' | as -o b.o");
    std::system("echo '.global sym0; .section .text; sym0: .8byte 0x40' | as -o c.o");
    std::system("ar rc libin.a c.o");
    std::system("ar rc libout.a b.o");
    int ret{std::system("./ld a.o libout.a && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Invalid_Ar5) {
    std::system("echo '.intel_syntax noprefix; .global _start; .section .text; _start: xor edi,edi; mov eax, 60; syscall' | as -o a.o");
    std::system("echo \"!<arch>\n I'mnotanelf\" > inv5lib.a");
    int ret{std::system("./ld a.o inv5lib.a && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Invalid_Object1) {
    std::system("echo '.intel_syntax noprefix; .global _start; .section .text; _start: xor edi,edi; mov eax, 60; syscall' | as -o a.o");
    std::system("echo \"\" > b.o");
    int ret{std::system("! ./ld a.o b.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------
TEST(Basic, Invalid_Object2) {
    std::system("echo '.intel_syntax noprefix; .global _start; .section .text; _start: xor edi,edi; mov eax, 60; syscall' | as -o a.o");
    std::system("echo \"notaheadernotaheadernotaheadernotaheadernotaheadernotaheadernotaheadernotaheadernotaheadernotaheadernotaheadernotaheadernotaheadernotaheadernotaheadernotaheadernotaheader\" > b.o");
    int ret{std::system("! ./ld a.o b.o && ./a.out")};
    EXPECT_EQ(WEXITSTATUS(ret), 0);
}
//---------------------------------------------------------------------------

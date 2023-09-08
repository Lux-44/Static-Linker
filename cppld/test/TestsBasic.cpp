#include "gtest/gtest.h"
#include "lib/CommandLineParser.hpp"

//---------------------------------------------------------------------------
using namespace cppld;
//---------------------------------------------------------------------------
TEST(Basic, Simple) {
    std::system("echo '.global _start; .section .text; _start: call exit' | as -o a.o");
    std::system("echo '.global exit; .section .text; exit: mov $60,%eax; syscall' | as -o b.o");
    std::system("./ld a.o b.o && ./a.out");
}

TEST(Basic, Global_Symbol_Undefined) {
    std::system("echo '.global _start; .extern sym; .section .text; _start: movabsq $sym, %rax; setz %dil; mov $60,%eax; syscall' | as -o a.o");
    std::system("! ./ld a.o");
}

TEST(Basic, Weak_Symbol_Undefined) {
    std::system("echo '.global _start; .weak weaksym; .section .text; _start: movabsq $weaksym, %rax; setz %dil; mov $60,%eax; syscall' | as -o a.o");
    std::system("! ./ld a.o && ./a.out");
}

TEST(Basic, Weak_Symbol_Single_Weak_Definition) {
    std::system("echo '.global _start; .weak weaksym; .section .text; _start: movq (weaksym), %rax; cmp $1, %rax; setne %dil; mov $60,%eax; syscall' | as -o a.o");
    std::system("echo '.weak weaksym; .section .rodata; weaksym: .8byte 1' | as -o b.o");
    std::system("./ld a.o b.o && ./a.out");
}

TEST(Basic, Weak_Symbol_Overriding_Global_Definition) {
    std::system("echo '.global _start; .weak weaksym; .section .text; _start: movq (weaksym), %rax; cmp $2, %rax; setne %dil; mov $60,%eax; syscall' | as -o a.o");
    std::system("echo '.weak weaksym; .section .rodata; weaksym: .8byte 1' | as -o b.o");
    std::system("echo '.global weaksym; .section .rodata; weaksym: .8byte 2' | as -o c.o");
    std::system("./ld a.o b.o c.o && ./a.out");
    std::system("./ld a.o c.o b.o && ./a.out");
    std::system("./ld a.o c.o && ./a.out");
    std::system("./ld a.o b.o && ! ./a.out");
}

TEST(Basic, Multiple_Weak_Symbol_Definitions) {
    std::system("echo '.global _start; .section .text; _start: movq (weaksym), %rax; cmp $2, %rax; setne %dil; mov $60,%eax; syscall' | as -o a.o");
    std::system("echo '.weak weaksym; .section .rodata; weaksym: .8byte 1' | as -o b.o");
    std::system("echo '.weak weaksym; .section .rodata; weaksym: .8byte 2' | as -o c.o");
    std::system("./ld a.o b.o c.o && ! ./a.out # first weak symbol wins, value 1 != 2");
    std::system("./ld a.o c.o b.o && ./a.out # first weak symbol wins, value 2 == 2");
    std::system("./ld a.o b.o && ! ./a.out");
    std::system("./ld a.o c.o && ./a.out");
    std::system("! ./ld a.o");
}

TEST(Basic, Section_Renaming_Merging) {
    std::system("echo '.global _start; .section .text.xxx; _start: mov $60,%eax; syscall' | as -o a.o");
    std::system("./ld a.o");
    std::system("readelf -SW a.out | ! grep -E ' \\.text[^ ]'");
    std::system("[ $(readelf -SW a.out | grep ' \\.text' | wc -l) = 1 ]");
}

TEST(Basic, Extraction_Order_of_Archives) {
    std::system("echo '.global _start; .section .text; _start: call exit' | as -o a.o");
    std::system("echo '.global exit; .section .text; exit: mov $60,%eax; syscall' | as -o b.o");
    std::system("echo '.global exit; .section .text; exit: mov $1,%edi; mov $60,%eax; syscall' | as -o c.o");
    std::system("ar rc b.a b.o");
    std::system("./ld a.o b.a && ./a.out");
    std::system("! ./ld a.o b.a c.o # duplicate definition of exit; b.o is extracted from b.a first");
    std::system("./ld a.o c.o b.a && ! ./a.out");
}
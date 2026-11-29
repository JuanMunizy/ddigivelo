/*
 * test_parse_bytes.c — regressão do parser de configuração do plugin.
 *
 * Compila o próprio BattleSpeedPlugin.c nesta unidade para testar funções
 * estáticas sem exportá-las da DLL.
 *
 * Uso (evita o bug do GCC com espaços no caminho do default-manifest.o):
 *   gcc -std=c99 -Wall -DTEST_DLL -shared -o build/test_parse_bytes.dll tests/test_parse_bytes.c -lkernel32 -luser32
 *   python -c "import ctypes; ctypes.WinDLL(r'build\test_parse_bytes.dll').run_tests()"
 */

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../src/BattleSpeedPlugin.c"

__declspec(dllexport) int run_tests(void)
{
    unsigned char out[MAX_EXPECTED];
    uint64_t value = 0;

    memset(out, 0, sizeof(out));
    assert(parse_bytes("01", out, MAX_EXPECTED) == 1);
    assert(out[0] == 0x01);

    memset(out, 0, sizeof(out));
    assert(parse_bytes("01 02 03", out, MAX_EXPECTED) == 3);
    assert(out[0] == 0x01 && out[1] == 0x02 && out[2] == 0x03);

    memset(out, 0, sizeof(out));
    assert(parse_bytes("0A,0B;0C", out, MAX_EXPECTED) == 3);
    assert(out[0] == 0x0A && out[1] == 0x0B && out[2] == 0x0C);

    memset(out, 0, sizeof(out));
    assert(parse_bytes("1", out, MAX_EXPECTED) == 0);

    /* Antes do fix, este caso retornava 2 e fazia o modo auto comparar um
     * byte inexistente quando state_width=2. */
    memset(out, 0, sizeof(out));
    assert(parse_bytes("01", out, MAX_EXPECTED) == 1);

    memset(out, 0, sizeof(out));
    assert(parse_bytes("0102", out, 1) == 1);
    assert(out[0] == 0x01);

    assert(parse_hex(" 0x10 ", &value) && value == 0x10);
    assert(parse_hex("ff", &value) && value == 0xFF);
    assert(!parse_hex("", &value));

    puts("test_parse_bytes: OK");
    return 1;
}

#ifndef TEST_DLL
int main(void)
{
    return run_tests() ? 0 : 1;
}
#endif

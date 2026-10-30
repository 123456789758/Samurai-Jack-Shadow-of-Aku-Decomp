MEMORY
{
    text : origin = 0x80003100
}

SECTIONS
{
    GROUP:
    {
        $SECTIONS
        .stack ALIGN(0x100):{}
    } > text

    /* SN's linker started the stack on a 0x100 boundary after .sdata2
       (_stack_end = 0x803C3E00), where dtk's default template does not align it. */
    _stack_end = (_f_sdata2 + SIZEOF(.sdata2) + 0xFF) & ~0xFF;
    _stack_addr = (_stack_end + 0xFFFF + 0x7) & ~0x7;
    _db_stack_addr = (_stack_addr + 0x2000);
    _db_stack_end = _stack_addr;
    /* The arena as OSInit sets it in the original DOL: it starts just past the stack
       (0x803D3E20, no 8 KB debugger stack) and ends at 0x81780000. */
    __ArenaLo = _stack_addr + 0x20;
    __ArenaHi = 0x81780000;
}

FORCEACTIVE
{
    $FORCEACTIVE
}

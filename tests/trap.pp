import "../src/platform.pp";

fn osbare_main(boot_info: *OsBareBootInfo) {
    if (boot_info == (0 as *OsBareBootInfo) || osbare_interrupts_init(100) != 0) {
        osbare_write("OSBARE TRAP SETUP FAIL\n");
        osbare_halt();
        return;
    }
    osbare_write("OSBARE TRAP ARM\n");
    osbare_trigger_invalid_opcode();
    osbare_write("OSBARE TRAP RETURNED\n");
    osbare_halt();
}


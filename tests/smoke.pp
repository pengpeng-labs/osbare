import "../src/platform.pp";

static entropy_bytes: [32]u8;
static block_write_buffer: [512]u8;
static block_read_buffer: [512]u8;
static packet_dma_arena: [35000]u8;
static packet_mac: [6]u8;
static packet_frame: [64]u8;
static packet_receive_buffer: [2048]u8;
static boot_bss_guard: [1048576]u8;

extern fn osbare_test_vga_prefix() -> int;
extern fn osbare_test_fpu_state() -> int;
extern fn osbare_test_kernel_end() -> u64;

fn fail(message: str) {
    osbare_write("OSBARE FAIL ");
    osbare_write(message);
    osbare_write("\n");
    osbare_halt();
}

fn check_boot(boot_info: *OsBareBootInfo) {
    if (sizeof[OsBareMemoryRegion]() != (32 as u64)
        || sizeof[OsBareBootModule]() != (32 as u64)
        || sizeof[OsBareBootInfo]() != (88 as u64)
        || sizeof[OsBareKeyEvent]() != (32 as u64)
        || sizeof[OsBareDateTime]() != (48 as u64)
        || sizeof[OsBarePacketRequirements]() != (32 as u64)) {
        fail("abi-size");
    }
    if (boot_info == (0 as *OsBareBootInfo)
        || boot_info.abi_version != (1 as u64)
        || boot_info.architecture != (1 as u64)
        || boot_info.boot_protocol != (1 as u64)
        || (boot_info.flags & (1 as u64)) == (0 as u64)
        || boot_info.raw_boot_info == (0 as u64)) {
        fail("boot-abi");
    }
    if (boot_info.memory_region_count == (0 as u64)
        || boot_info.memory_region_count > (64 as u64)) {
        fail("memory-region-count");
    }
    let regions: *OsBareMemoryRegion = osbare_memory_regions(boot_info);
    let index: int = 0;
    let usable: bool = false;
    while (index < boot_info.memory_region_count as int) {
        if (regions[index].kind == (1 as u64) && regions[index].length > (0 as u64)) {
            usable = true;
        }
        index = index + 1;
    }
    if (!usable) { fail("usable-memory"); }
    if (boot_info.boot_module_count != (1 as u64)) { fail("boot-module-count"); }
    let modules: *OsBareBootModule = osbare_boot_modules(boot_info);
    if (modules[0].end - modules[0].start != (5 * 1024 * 1024) as u64
        || modules[0].start < osbare_test_kernel_end()) {
        fail("boot-module-range");
    }
    let module: *u8 = modules[0].start as *u8;
    let module_prefix: str = "osbare-large-module-v1";
    index = 0;
    while (index < len(module_prefix) as int) {
        if (module[index] != module_prefix[index]) { fail("boot-module-prefix"); }
        index = index + 1;
    }
    let module_suffix: str = "OSBARE_MODULE_END";
    index = 0;
    while (index < len(module_suffix) as int) {
        if (module[(5 * 1024 * 1024) - len(module_suffix) as int + index]
            != module_suffix[index]) { fail("boot-module-suffix"); }
        index = index + 1;
    }
    if (boot_bss_guard[0] != (0 as u8)
        || boot_bss_guard[524287] != (0 as u8)
        || boot_bss_guard[1048575] != (0 as u8)) { fail("boot-bss-zero"); }
    boot_bss_guard[0] = 1 as u8;
    boot_bss_guard[1048575] = 1 as u8;
    osbare_write("OSBARE MODULE ISOLATION PASS\n");
    if (boot_info.command_line == (0 as u64)
        || boot_info.command_line_length == (0 as u64)) {
        fail("command-line");
    }
    osbare_write("OSBARE BOOT ABI PASS\n");
    osbare_write("OSBARE MEMORY PASS\n");
}

fn check_rtc_entropy() {
    let time: OsBareDateTime;
    if (osbare_rtc_read(&time) != 0 || time.year < (2024 as u64)
        || time.month < (1 as u64) || time.month > (12 as u64)) {
        fail("rtc");
    }
    osbare_write("OSBARE RTC PASS\n");

    let entropy_result: int = osbare_entropy_fill(ptr_to_int(&entropy_bytes[0]), 32);
    if (entropy_result == 32) {
        let index: int = 0;
        let nonzero: bool = false;
        while (index < 32) {
            if (entropy_bytes[index] != (0 as u8)) { nonzero = true; }
            index = index + 1;
        }
        if (!nonzero) { fail("entropy-zero"); }
        osbare_write("OSBARE ENTROPY PASS\n");
    } else if (entropy_result == -1) {
        osbare_write("OSBARE ENTROPY UNAVAILABLE PASS\n");
    } else {
        fail("entropy");
    }
}

fn check_block() {
    let sectors: int = osbare_block_probe();
    if (sectors < 16) { fail("block-probe"); }
    let index: int = 0;
    while (index < 512) {
        block_write_buffer[index] = ((index * 17 + 3) & 255) as u8;
        block_read_buffer[index] = 0 as u8;
        index = index + 1;
    }
    if (osbare_block_write(8 as u64, ptr_to_int(&block_write_buffer[0]), 512) != 512
        || osbare_block_flush() != 0
        || osbare_block_read(8 as u64, ptr_to_int(&block_read_buffer[0]), 512) != 512) {
        fail("block-io");
    }
    index = 0;
    while (index < 512) {
        if (block_read_buffer[index] != block_write_buffer[index]) { fail("block-data"); }
        index = index + 1;
    }
    osbare_write("OSBARE BLOCK PASS\n");
}

fn check_packet() {
    let requirements: OsBarePacketRequirements = osbare_packet_requirements();
    if (requirements.arena_size > (35000 as u64)
        || requirements.maximum_frame_size < (64 as u64)) {
        fail("packet-requirements");
    }
    if (osbare_packet_init(ptr_to_int(&packet_dma_arena[0]), 35000 as u64) != 0
        || osbare_packet_mac(ptr_to_int(&packet_mac[0]), 6) != 6) {
        fail("packet-init");
    }
    let index: int = 0;
    while (index < 6) {
        packet_frame[index] = 255 as u8;
        packet_frame[index + 6] = packet_mac[index];
        index = index + 1;
    }
    packet_frame[12] = 0x08 as u8;
    packet_frame[13] = 0x06 as u8;
    packet_frame[14] = 0 as u8;
    packet_frame[15] = 1 as u8;
    packet_frame[16] = 0x08 as u8;
    packet_frame[17] = 0 as u8;
    packet_frame[18] = 6 as u8;
    packet_frame[19] = 4 as u8;
    packet_frame[20] = 0 as u8;
    packet_frame[21] = 1 as u8;
    index = 0;
    while (index < 6) {
        packet_frame[22 + index] = packet_mac[index];
        packet_frame[32 + index] = 0 as u8;
        index = index + 1;
    }
    packet_frame[28] = 10 as u8;
    packet_frame[29] = 0 as u8;
    packet_frame[30] = 2 as u8;
    packet_frame[31] = 15 as u8;
    packet_frame[38] = 10 as u8;
    packet_frame[39] = 0 as u8;
    packet_frame[40] = 2 as u8;
    packet_frame[41] = 2 as u8;
    index = 42;
    while (index < 60) {
        packet_frame[index] = index as u8;
        index = index + 1;
    }
    if (osbare_packet_send(ptr_to_int(&packet_frame[0]), 60) != 60) {
        fail("packet-send");
    }
    if (osbare_packet_send(ptr_to_int(&packet_frame[0]), 8) != -1
        || osbare_packet_receive(ptr_to_int(&packet_frame[0]), -1) != -1) {
        fail("packet-bounds");
    }
    osbare_write("OSBARE PACKET TX PASS\n");
}

fn check_packet_receive() {
    let deadline: u64 = osbare_clock_ticks() + (100 as u64);
    while (osbare_clock_ticks() < deadline) {
        let size: int = osbare_packet_receive(ptr_to_int(&packet_receive_buffer[0]), 2048);
        if (size >= 42) {
            let ours: bool = true;
            let index: int = 0;
            while (index < 6) {
                if (packet_receive_buffer[index] != packet_mac[index]) { ours = false; }
                index = index + 1;
            }
            if (ours && packet_receive_buffer[12] == (0x08 as u8)
                && packet_receive_buffer[13] == (0x06 as u8)
                && packet_receive_buffer[20] == (0 as u8)
                && packet_receive_buffer[21] == (2 as u8)) {
                osbare_write("OSBARE PACKET RX PASS\n");
                osbare_write("OSBARE PACKET PASS\n");
                return;
            }
        } else if (size < 0 && size != -2) {
            fail("packet-receive");
        }
        osbare_interrupt_wait();
    }
    fail("packet-receive-timeout");
}

fn check_events() {
    if (osbare_interrupts_init(100) != 0) { fail("interrupt-init"); }
    let start: u64 = osbare_clock_ticks();
    while (osbare_clock_ticks() < start + (3 as u64)) {
        osbare_interrupt_wait();
    }
    osbare_write("OSBARE TIMER PASS\n");
    let resumed: u64 = osbare_clock_ticks();
    osbare_interrupt_wait();
    let spin: int = 0;
    while (osbare_clock_ticks() == resumed && spin < 100000000) {
        spin = spin + 1;
    }
    if (osbare_clock_ticks() == resumed) { fail("wait-interrupt-state"); }
    osbare_write("OSBARE WAIT INTERRUPT STATE PASS\n");
    check_packet_receive();
    osbare_write("OSBARE WAIT KEYBOARD\n");
    let event: OsBareKeyEvent;
    let deadline: u64 = osbare_clock_ticks() + (300 as u64);
    while (osbare_clock_ticks() < deadline) {
        osbare_interrupt_wait();
        if (osbare_keyboard_poll(&event) == 1
            && event.scan_code == (0x1E as u64) && event.pressed == (1 as u64)) {
            if (osbare_keyboard_dropped() != (0 as u64)) { fail("keyboard-dropped"); }
            osbare_write("OSBARE KEYBOARD PASS\n");
            return;
        }
    }
    fail("keyboard-timeout");
}

fn osbare_main(boot_info: *OsBareBootInfo) {
    osbare_write("OSBARE 0.1\n");
    if (osbare_test_vga_prefix() != 0) { fail("vga"); }
    osbare_write("OSBARE VGA PASS\n");
    if (osbare_test_fpu_state() != 0) { fail("fpu-state"); }
    osbare_write("OSBARE FPU PASS\n");
    check_boot(boot_info);
    check_rtc_entropy();
    check_block();
    check_packet();
    check_events();
    osbare_write("OSBARE READY\n");
    osbare_halt();
}

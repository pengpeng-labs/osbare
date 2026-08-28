struct OsBareMemoryRegion {
    base: u64,
    length: u64,
    kind: u64,
    reserved: u64,
}

struct OsBareBootModule {
    start: u64,
    end: u64,
    name: u64,
    name_length: u64,
}

struct OsBareBootInfo {
    abi_version: u64,
    architecture: u64,
    boot_protocol: u64,
    flags: u64,
    raw_boot_info: u64,
    memory_regions: u64,
    memory_region_count: u64,
    boot_modules: u64,
    boot_module_count: u64,
    command_line: u64,
    command_line_length: u64,
}

struct OsBareKeyEvent {
    scan_code: u64,
    pressed: u64,
    extended: u64,
    reserved: u64,
}

struct OsBareDateTime {
    year: u64,
    month: u64,
    day: u64,
    hour: u64,
    minute: u64,
    second: u64,
}

struct OsBarePacketRequirements {
    arena_size: u64,
    arena_alignment: u64,
    maximum_frame_size: u64,
    reserved: u64,
}

extern fn osbare_console_clear();
extern fn osbare_console_write(data: u64, length: int);
extern fn osbare_halt();
extern fn osbare_reboot();

extern fn osbare_interrupts_init(frequency_hz: int) -> int;
extern fn osbare_interrupt_wait();
extern fn osbare_clock_ticks() -> u64;
extern fn osbare_keyboard_poll(event: *OsBareKeyEvent) -> int;
extern fn osbare_keyboard_dropped() -> u64;
extern fn osbare_trigger_invalid_opcode();

extern fn osbare_entropy_fill(destination: u64, length: int) -> int;
extern fn osbare_rtc_read(result: *OsBareDateTime) -> int;

extern fn osbare_block_probe() -> int;
extern fn osbare_block_read(sector: u64, destination: u64, capacity: int) -> int;
extern fn osbare_block_write(sector: u64, source: u64, length: int) -> int;
extern fn osbare_block_flush() -> int;

extern fn osbare_packet_requirements() -> OsBarePacketRequirements;
extern fn osbare_packet_init(arena: u64, arena_size: u64) -> int;
extern fn osbare_packet_mac(destination: u64, capacity: int) -> int;
extern fn osbare_packet_send(source: u64, length: int) -> int;
extern fn osbare_packet_receive(destination: u64, capacity: int) -> int;

fn osbare_write(value: str) {
    osbare_console_write(ptr_to_int(value), len(value) as int);
}

fn osbare_memory_regions(info: *OsBareBootInfo) -> *OsBareMemoryRegion {
    return info.memory_regions as *OsBareMemoryRegion;
}

fn osbare_boot_modules(info: *OsBareBootInfo) -> *OsBareBootModule {
    return info.boot_modules as *OsBareBootModule;
}


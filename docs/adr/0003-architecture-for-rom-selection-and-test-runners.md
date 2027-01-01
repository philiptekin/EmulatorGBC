# ADR-0003: Separate ROM Selection and Test Execution from Emulator Hardware

- **Status:** Proposed
- **Date:** 2027-01-01

## Context

The emulator currently mixes several concerns:

- selecting a default ROM or test-ROM directory
- loading and validating a cartridge
- owning CPU and memory hardware
- running CPU instructions
- detecting test-ROM results
- reporting test output

ROM discovery and test execution are application concerns, not Game Boy hardware
concerns. They should not require changes to `EmulatorDMG`, `Cartridge`, `Bus`,
`Cpu`, or timer hardware.

The repository also needs to run real test ROMs, including Mooneye ROMs. These
tests have different completion protocols and result reporting. A test runner
should be replaceable without duplicating emulator construction or hardware
execution.

## Decision

Use composition and a small reusable execution loop. Do not introduce Strategy,
inheritance, or a plugin system unless more than one runtime-selectable execution
policy exists.

### ROM selection

Introduce a `RomCatalog` that stores configured paths:

- one default ROM path
- one test-ROM directory

It will:

- resolve an explicit ROM file path
- validate that it is a regular `.gb` file
- enumerate `.gb` files from the configured test directory
- return sorted paths
- report invalid file/directory/no-ROM states distinctly

`RomCatalog` must not load ROM bytes or own emulator state.

Path discovery should happen outside `EmulatorDMG`.

### Cartridge loading

`Cartridge` remains responsible for:

- loading ROM bytes
- validating the minimum header and checksums
- parsing cartridge metadata
- allocating external RAM
- selecting a mapper
- exposing cartridge ROM/RAM reads and writes

ROM loading and test-runner result handling are separate concerns.

### Emulator ownership

`EmulatorDMG` represents one emulator instance. It will own:

- `Cartridge`
- `Bus`
- `Cpu`

`Bus` will borrow the `Cartridge` reference. `Cpu` will borrow the `Bus`
reference.

`EmulatorDMG` should expose an initialize-and-step interface and enough access
to inspect CPU/bus state for a test runner:

```cpp
bool Initialize();
int32_t Step();
const cpu::Cpu& GetCpu() const;
const memory::Bus& GetBus() const;
```

`EmulatorDMG` should not discover ROM directories or implement Mooneye result
protocols.

### Test runners

Create a dedicated test runner, initially for Mooneye tests.

The test runner will:

- receive a ROM path
- construct `EmulatorDMG`
- initialize the emulator
- execute CPU steps up to a limit
- detect test completion
- classify pass/fail/timeout
- report the result

The runner should use an execution policy only if multiple test protocols need
to share the loop.

The initial policy abstraction can be a small interface or template policy:

```cpp
class RunPolicy {
 public:
  virtual ~RunPolicy() = default;

  virtual void OnStep(const EmulatorDMG&, uint8_t opcode, int32_t cycles) = 0;
  virtual bool IsComplete() const = 0;
  virtual RunStatus GetResult() const = 0;
};
```

The policy is not required to control CPU, timer, PPU, or cartridge behavior.
It controls test completion and result classification.

### Hardware ownership

`Bus` will own memory-mapped hardware components:

- `Hram`
- `Wram`
- `Vram`
- `InterruptController`
- `TimerDMG`
- future PPU and serial components

`InterruptController` will own IE/IF state and request/acknowledge interrupt
sources. `Cpu` will own IME and perform interrupt dispatch.

`TimerDMG` will own DIV/TIMA/TMA/TAC state and request timer interrupts through
`InterruptController`.

## Timing decision

The initial CPU execution model remains instruction-at-a-time:

- `Cpu::Step()` executes one instruction.
- `Cpu::Step()` returns elapsed T-cycles.
- The system coordinator advances timed hardware components using those cycles.

This is sufficient for a basic timer and many CPU tests.

The eventual shared scheduler should not require threads. CPU, timer, PPU,
serial, DMA, and interrupt behavior can remain single-threaded components
sharing a logical cycle timeline.

A shared scheduler should be added when concrete tests require exact event
ordering inside a CPU instruction, such as:

- timer overflow/reload versus a register write
- PPU mode changes versus CPU memory access
- interrupt dispatch versus timer/PPU requests
- OAM DMA timing

The scheduler refactor is not required for the initial test runner.

## Consequences

### Positive

- `EmulatorDMG` remains a one-ROM emulator instance.
- ROM discovery is independent of hardware execution.
- Test runners can be added without duplicating emulator construction.
- Test protocol changes do not alter cartridge or bus behavior.
- Hardware ownership remains explicit.
- A shared timing scheduler can be introduced later without changing ROM
  discovery or test policy ownership.

### Negative

- `EmulatorDMG` requires accessors or a callback/step result for test runners.
- The initial instruction-at-a-time timing model cannot represent every
  intra-instruction hardware interaction.
- A test runner and execution policy add interfaces that are unnecessary until
  more than one test protocol exists.

## Revisit when

- There are at least two test protocols.
- Exact register-write timing fails real timing tests.
- PPU and OAM timing require cycle-level coordination.
- ROM discovery needs reusable configured path state.

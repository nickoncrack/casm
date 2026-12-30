# Documentation

## Table of contents
0. Definitions<br>
    - 0.1. Data type definitions<br>
    - 0.2. IEEE 754 representation of floating-point values<br>
    - 0.3. Notation<br>
    - 0.4. Stack<br>
1. Registers<br>
    - 1.1. Register table<br>
    - 1.2. Internal registers<br>
    - 1.3. The flags register<br>
    - 1.4. Processor state on BIOS handoff<br>
2. Memory<br>
    - 2.1. Memory operations<br>
    - 2.2. Paging<br>
        - 2.2a. Translation Lookaside Buffer (TLB)<br>
    - 2.3. Memory table on BIOS handoff<br>
    - 2.4. BIOS memory region<br>
    - 2.5. Post-init memory table<br>
3. Interrupts<br>
    - 3.1. Interrupt Descriptor Table (IDT) format<br>
    - 3.2. List of interrupt requests and interrupt exceptions<br>
    - 3.3. Interrupt return mechanism (`iret`)<br>
    - 3.4. Interrupt handling<br>
    - 3.5. The BIOS interrupt (`int 0x80`)<br>
4. Instruction and micro-operation timing<br>
    - 4.1. Micro-operations & timing<br>
    - 4.2. Instruction microcode<br>
5. Instruction Set Architecture<br>
    - 5.1. Instruction encoding<br>
        - 5.1a. Instruction postfix<br>
        - 5.1b. Operand encoding<br>
        - 5.1c. Displacement<br>
    - 5.2. Standard instructions<br>
    - 5.3. Debug instructions<br>
    - 5.4. Assembly<br>
        - 5.4a. Directives<br>
        - 5.4b. Predefined symbols<br>
        - 5.4c. Structs<br>
6. Floating-point value implementation<br>
    - 6.1. IEEE 754 representation<br>
    - 6.2. Standard operations<br>
        - 6.2a. `mov` & memory operations<br>
7. Protection<br>
    - 7.1. Privilege levels, CPL & IOPL<br>
    - 7.2. Privileged instructions<br>


## 0. Definitions
### 0.1. Data type definitions
| Type | Width | Range (unsigned) | Instruction Suffix |
| --- | --- | --- | --- |
| byte | 8 bits | 255 | b |
| word | 16 bits | 65,535 | w |
| dword | 32 bits | 4,294,967,295 | d |
| qword | 64 bits | 18,446,744,073,709,551,616 | q |
| float | 32 bits | 3.4×10<sup>38</sup>* | f |
| double | 64 bits | 1.7×10<sup>308</sup>**| lf |

+ All instructions involving a memory operation must explicitly specify operation width (i.e movb, pushw, etc.).
+ Instructions without an explicit width that attempt memory dereference cause an invalid opcode exception.
+ Standard operations between 32-bit and 64-bit registers are not allowed.
+ Signed integers are represented using two's complement.

<sub>\*float complete range: ±3.4×10<sup>-38</sup> to ±3.4×10<sup>38</sup></sub><br>
<sub>\*\*double complete range: ±1.7×10<sup>-308</sup> to ±1.7×10<sup>308</sup></sub>
<br>

#### Endianness
+ **Memory**: big endian
+ **Instructions**: big endian
+ **Registers**: endian neutral

### 0.2. IEEE 754 representation of floating-point values.
The floating-point value representation in this architecture is identical to the IEEE 754 representation, although the instruction implementation details might differ.

+ Single-precision floating point value

```
 31  30         22       0
+---+----------+----------+
| S | Exponent | Fraction |
+---+----------+----------+
```

+ Double-precision floating point value

```
 63  62         51       0
+---+----------+----------+
| S | Exponent | Fraction |
+---+----------+----------+
```

Formula: $F = (-1)^S\times2^{2^{l-1}-1-E}\times(f+1)$

<sub>S: Sign bit, l: length of exponent field in bits, E: exponent, f: fraction</sub>
<br>

### 0.3. Notation
+ `op1, op2`: operands of an instruction (`op1` is the destination, `op2` is the source)
+ `[addr]`: memory dereference
+ `addr+n`: symbolic addition (strictly in bytes)
+ `instruction[x]`: instruction with any operation width
+ `jcc`: any conditional variant of the `jmp` instruction
+ `#s`: size of struct `s`
+ A semicolon is used to denote a comment.
<br>

### 0.4. Stack
+ Grows downwards (stack pointer is decremented on push)
+ Instructions that involve stack operations and don't encode an explicit memory width are dword by default (push, pop, call, ret)
<br>

## 1. Registers
The available registers are:
+ `a, b, c, d, h, l`, which are the standard general purpose 32-bit registers.
+ `d0-d3`, 64-bit double-precision floating point registers (not implemented)
+ `ip` is the instruction pointer, it points to the first byte of the current instruction.
+ `sp` is the stack pointer.
+ `bp` is the base pointer, which points to an address in the stack. It is used for storing the arguments and return address of a C function.
+ `flags` contains information about the instruction that is currently being executed and about the processor's state.

### 1.1. Register table
The following table contains a number corresponding to each register and which instructions can be used to modify each register.

| Value | Register |
| --- | --- |
| 0x00-0x05 | Registers A-D, H, L |
| 0x06 | Stack pointer (sp) |
| 0x07 | Base pointer (bp) |
| 0x08 | Control register (cr0) |
| 0x09 | Control register (cr1) |
| - | flags |
| - | Instruction pointer (ip) |
| - | Page table register (pt) |
| - | Interrupt mask register (imr) |


### 1.2. Internal registers
The processor also uses certain internal registers (which are in no way accessible to the programmer) for microcode execution:

| Register | Width | Description |
| --- | --- | --- |
| MAR | 32 bits | Memory Address Register: contains the address of the memory operation to be executed. |
| MDR | 32 bits | Memory Data Register: contains the data read from a memory read or the data to be written in a write operation. |
| FETCHR | 64 bits | Contains the bytes fetched by the fetch micro-operation. If less than 4 bytes are unbuffered, the fetch operation will still fetch 4 bytes, fill the fetch register and discard the rest. |
| RR | 8 bits | Register register: If a register is fetched for a destination operand then its value will be stored in this register. |
| OP1 | 32 bits | Evaluated value of the destination operand. |
| OP2 | 32 bits | Evaluated value of the source operand. |
| RES | 32 bits | ALU result register. |
| ISR | 32 bits | Interrupt Status Register: contains the pending interrupts |
| FSR | 8 bits | Fault Status Register: contains error information of the last exception |
| FAR | 32 bits | Fault Address Register: contains the address in which the fault occurred |

### 1.3. The `flags` register
```
 15       8     5    4                0
+----------+-----+----+----+---+---+---+
| Reserved | CPL | IF | OF | C | Z | N |
+----------+-----+----+----+---+---+---+
```

| Flag | Length | Description |
| --- | --- | --- |
| N | 1 bit | Negative flag, set by arithmetic operations when the result is negative
| Z | 1 bit | Zero flag, set by arithmetic operations when the result is zero |
| C | 1 bit | Carry flag, set by arithmetic operations when the most significant bit produces a carry-out |
| OF | 1 bit | Overflow flag, defined as the XOR of the carry flag and the carry-out of the most significant bit |
| IF | 1 bit | Interrupt flag, if set, interrupts are enabled. Can be toggled by `cli` and `sti` |
| CPL | 3 bits | Current Privilege Level |

### 1.4. Control registers
Control registers are privileged registers that can change the general behavior of the processor. So far, control registers are used to control paging.

+ `cr0`: Currently controls paging features

| Bit | Flag | Description
| --- | --- | --- |
| 0 | PG | Paging enable |
| 1 | WP | Enforce write protection in kernel mode |
| 2 | XP | Enforce execute protection in kernel mode |
| 3 | AC | Alignment checking enable |
| 4 | SMEP | Supervisor Mode Execution Prevention: prevent kernel mode execution of user pages (not implemented) |

+ `cr1`: Page table address


### 1.5. Processor state on BIOS handoff
+ `a, b, c, d, h, l` = `0x00000000`
+ `d0, d1, d2, d3` = `0x0000000000000000`
+ `ip` = `0x00011000`
+ `sp, bp` = `0x0007FFFF`
+ `cr0` = `0x00000002`
+ `cr1` = `0x00000000`
+ `flags` = `0x0000` (CPL = 0, interrupts disabled)
<br>

## 2. Memory
### 2.1. Memory operations
The processor communicates with the memory using 3 lines:
| Line | Type | Width | Description |
| --- | --- | --- | --- |
| Address line | Simplex (cpu -> memory)| 32 bits | Address of the operation to be executed |
| Data line | Half duplex | 32 bits | Data to be written/data read |
| Write flag | Simplex (cpu -> memory) | 1 bit | If set, the processor sends a write request |

An instruction that writes data to the memory using memory dereferences basically follows this process:<br>
1. Set `mar` to the physical address of the data to be written
2. Set `mdr` to the data to write
3. Set `write`
4. Send memory request

### 2.2. Paging 
Paging is disabled on reset and can be enable through the `cr0` register using the standard register operations (`mov`, `or`, etc.) as explained in the registers section. Write and execute protection is enforced by default, as well as kernel execution of userspace code.


A page table entry is defined as follows:
```c
struct page {
    uint32_t physical_addr;
    uint8_t present: 1;
    uint8_t kernel: 1;
    uint8_t perms: 3;
    uint8_t reserved: 3;
} __attribute__((packed));
```
The permissions field is 3 bits long and contains the following permission in order (most significant to least significant bit): execute, write, read.

<br>

In order to avoid zero pointer dereferences during page allocation the page at `0x00000000` should be left unmapped, so any dereference to an address lower than `0x1000` causes a page fault. The same mechanism should be implemented for avoiding stack overflow. If a program causes the stack to overflow, a page fault is triggered as execution has reached the guard page.

## 3. Interrupts
### 3.1. Interrupt descriptor table
The default interrupt descriptor table is stored at `0x00063000` and is set up by the BIOS. A new IDT can be loaded via the `lidt` instruction. 
The IDT is essentially a list of addresses, the index corresponds to the interrupt number and its value is the address of the handler.
<br>

### 3.2. List of interrupt requests and interrupt exceptions
| Index | Type | Description |
| --- | --- | --- |
| 0x00 | Exception | Division by zero |
| 0x01 | Exception | Alignment check |
| 0x02 | Exception | Invalid opcode |
| 0x03 | Exception | Privilege fault |
| 0x04 | Exception | Page fault |
| 0x10 | Request | System timer |
| 0x11 | Request | Keyboard |
| 0x80 | Request | BIOS interrupt |

### 3.3. Interrupt return (`iret`)
When the execution of an invoked interrupt has completed, it must return to the caller. On a system that runs exclusively on CPL=0, `ret` would suffice. However, on a system with multiple privilege levels (for example user mode with system calls), once the interrupt returns it is required to restore the previous privilege level - to pop to the `flags` register. So `iret`, in addition to popping to the instruction pointer, it also pops to the flags register.
<br>

### 3.4. Interrupt handling
Any interrupt can be invoked via the `int n` instruction, which is essentially equivalent to:
```asm
push ip
push flags
jmp idt[n]
```

+ If the IDT entry of an exception is 0, the internal interrupt handler will throw a page fault, as the handler attempted to access non-paged memory. For IRQs, the entry is ignored and a handler is never called.
<br>

### 3.5. The BIOS interrupt (`int 0x80`)
The BIOS utilizes a jump table to execute various functions based on the processor's state before the interrupt invocation.
<br>

## 4. Instruction and micro-operation timing
This architecture includes an (arbitrarily) defined list of micro-operations that instructions use, and their timing. The following table shows the amount of cycles a micro-operation takes to complete its execution.

### 4.1 Micro-operations & timing
| Operation | Cycles |
| --- | --- |
| Read register | 0 |
| Write to register | 0 |
| Jump to address | 0 |
| Read/fetch a memory operand | 1 |
| Write a memory operand | 1 |
| Decode instruction and generate microcode | 1 |
| ALU operation* | 1 |

<sub>*those include: ADD, SUB, AND, XOR, OR, SHL, SHR</sub>
<br>

### 4.2 Instruction microcode
Each instruction, apart from the microprogram it has to execute, it has additional fetch cycles in order to fetch the instruction bytes. The number of fetch cycles for an instruction is greater than a standard memory read, since the opcode has to be fetched first, as the decoder needs to identify the type of the to-be-executed instruction.

#### Example: `addd [a+4], imm32`
The following microcode assumes that the fetch register is empty

1. Fetch 4 bytes (opcode, imm flags, postfix, register, `imm[0]`) (1 cycle)
2. Decode instruction and generate microcode (1 cycle)
3. Fetch 4 bytes (`imm[1:3]`, displacement) (1 cycle)
4. Execute `res <- a+4` (1 cycle)
5. Execute `mar <- res` (0 cycles)
6. Read memory (1 cycle)
7. Execute `res <- mdr + imm32` (1 cycle)
8. Execute `mdr <- res` (0 cycles)
9. Write memory (1 cycle)

Total: 7 cycles


## 5. Instruction Set Architecture
### 5.1. Instruction encoding
Instructions are generally encoded into the following format. Not all instructions contain all of the following fields, as they are not needed (i.e. `jmp`, `ret`, etc.)

```
 Low addr                                    High addr
+--------+---------+----------+--------------+
| Opcode | Postfix | Operands | Displacement |
+--------+---------+----------+--------------+
```

Instructions that take any number of operands have 2 additional bits of information, which are the `imm` flags for both operands. If the $i$-th `imm` bit is set then operand $i$ contains an immediate, if unset, the operand contains a register. Since the opcode field is 8 bits long and it contains those 2 additional bits, the actual opcode number occupies 6 bits.

#### 5.1a. Postfix
The postfix is an information field that is not present in all instructions. Instructions that do not allow memory dereferences do not have a postfix (therefore do not support displaced operands) as the 6 out of the 8 bits are redundant.

The postfix field has a length of 8 bits, 4 for each operand. In most instructions, it contains information regarding the operand's type, and whether displacement must applied. It is used to fetch the rest of the instruction accordingly. The postfix field's purpose can vary for each instruction; this is the most common form.

The postfix follows the following format:
```

 7       5     2    0 (bits)
+-------+-------+----+
| DEREF | WIDTH | DS |
+-------+-------+----+
```

Each field that contains information about a specific operand is 2 bits long, as it contains the flag for both operands. The most significant bit represents the destination operand's flags, and the least significant bit represents the source operand's flags.

| Flag | Description |
| --- | --- |
| DEREF | Memory dereference |
| WIDTH | Dereference width (4 bits) |
| DS | If set, the instruction's operand is offset. The decoder must fetch the displacement field |


Dereference width field:
```
       3       2      1      0 (bits)
+-------+-------+------+------+
| Qword | Dword | Word | Byte |
+-------+-------+------+------+
```


#### 5.1b. Operands
Operands do not have a fixed length in the instruction string. The operands field length can range from 1 to 16 bytes, depending on the instruction.

+ If `IMM` is unset for an operand, then that operand will occupy 1 byte in the instruction. If it is unset for both operands, then both operands will be stored in 1 byte. The same applies for double precision floating-point registers
+ If the instruction involves floating-point arithmetic and accepts floating-point immdiates and `DP` is set for an operand, it will occupy 8 bytes.

+ Immediate value encoding<br>
Immediate values are encoded directly into the operand according to its endianness. Unsigned integers are encoded into big endian, signed integers are encoded using two's complement in big endian and floats are encoded according to the IEEE 754 standard.
Instructions that expect 64-bit values (i.e. `movq`, etc.) fetch 64 bits for immediate operands instead of 32.

+ Register encoding<br>
Registers are converted into a 4-bit integer and placed into the respective operand. If both operands are registers, the high bytes contain the register in operand 1 and the low bytes contain the register in operand 2. If the instruction contains only 1 register in its operands then the 4-bit value is shifted left by 4 bits and placed in 1 byte.

+ Memory dereferences<br>
If the source operand contains a memory dereference, the byte string of the operands in the instruction remains exactly the same and only the opcode postfix is changed. However, if the destination operand contains a dereference, then the width of the source operand is determined by the dereference width.
<br>

Example:<br>
`mov c, 0x1000` and `movd c, [0x1000]` have identical operand sections: `02 00 00 10 00`, but `movw [c], 0x1000` has: `02 10 00`, since the destination operand is dereferenced and the dereference width is 16 bits (not implemented yet)


#### 5.1c. Displacement
If `DS` is set for an operand, the decoder fetches 1 byte (after both operands have been fetched), which contain the displacement information (therefore displacement ranges from -128 to 127)


Instruction encoding example:
```
movd [d+32], 0xDEADBEEF

opcode = 000011 01 (opcode = 0x03)
postfix = 10 0100 10 (=0x92)
register = 0000 0011 (=0x03)
displacement = 32 (=0x20)

is encoded to:
0D 92 30 DE AD BE EF 20
```

### 5.2. Standard instructions
The following table contains a list of instructions and their respective opcodes. Some instructions have a separate page which includes a detailed specification on the instruction's function and execution process. The arithmetic operations are defined in the page of the respective arithmetic instruction using logic gates.

<sub>The opcode field in this table is referring to the 7 bit field in the instruction. Information whether an instruction accepts both immediate and register operands is found in the instruction's separate page</sub>

| Opcode | Instruction |
| ---       | ---   |
| 0x00      | NOP                                                   |
| 0x02      | [ADD](docs/ADD.md)                                    | 
| 0x03      | [MOV](docs/MOV.md)                                    |
| 0x04      | [CMP](docs/CMP.md)                                    |
| 0x05-0x0C | [JCC](docs/JMP.md#conditional-jump-instructions)      |
| 0x0D      | PUSH  |
| 0x0E      | POP   |
| 0x0F      | [CALL](docs/CALL.md)                                  |
| 0x10      | [RET](docs/CALL.md)                                   |
| 0x11      | [JMP](docs/JMP.md)                                    |
| 0x12      | [LIDT](docs/INT.md#lidt-instruction)                  |
| 0x13      | [INT](docs/INT.md)                                    |
| 0x14      | [CLI](docs/INT.md#cli--sti-instructions)              |
| 0x15      | [STI](docs/INT.md#cli--sti-instructions)              | 
| 0x16      | [SUB](docs/SUB.md)                                    |
| 0x17      | DIV   | 
| 0x18      | IN    |
| 0x19      | OUT   | 
| 0x1A      | MUL   |
| 0x1B      | [IRET](docs/INT.md#iret-instruction)                  |
| 0x1C      | PUSHA |
| 0x1D      | POPA  |
| 0x1E      | OR    |
| 0x1F      | XOR   |
| 0x20      | NOT   |
| 0x21      | AND   |
| 0x22      | LSH   |
| 0x23      | RSH   |
| 0x25      | LPT   |
| 0x26-0x2B | [JCC](docs/JMP.md#conditional-jump-instructions)      |

## 5.3. Debug instructions
These instructions are only used for debugging the emulator and would not exist in a hypothetical hardware implementation of this architecture, and their use should generally be avoided.

| Opcode | Mnemonic | Description
| --- | --- | --- |
| 0x7D | MDUMP | Dumps the region around the given address. The programmer must also specify region size |
| 0x7E | DUMP | Dumps the current state of the processor to the terminal |
| 0x7F | END | Marks the end of the program execution |

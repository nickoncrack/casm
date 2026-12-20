## Standard JMP instruction
The standard `jmp` instruction performs a jump by setting the instruction pointer to the operand.

### Instruction information
<table>
  <tr>
    <th>Opcode</th>
    <td>0x11</td>
  </tr>
  <tr>
    <th>Operand count</th>
    <td>1</td>
  </tr>
  <tr>
    <th>Allows immediate operands?</th>
    <td>Yes</td>
  </tr>
  <tr>
    <th>Allows memory operands?</th>
    <td>No</td>
  </tr>
  <tr>
    <th>Allows operand displacement?</th>
    <td>No</td>
  </tr>
  <tr>
    <th>Flags modified</th>
    <td>None</td>
  </tr>
  <tr>
    <th>Flags read</th>
    <td>None</td>
  </tr>
  <tr>
    <th>Registers modified</th>
    <td>IP</td>
  </tr>
  <tr>
    <th>Registers read</th>
    <td>SRC</td>
  </tr>
  <tr>
    <th>CPL requirement</th>
    <td>None</td>
</table>
<br>


## Conditional jump instructions
The conditional jump instruction family works by reading the flags register and whether the jump is performed depends on if the required flag is set or not.

+ Direct flag conditional jumps
The direct flag conditional flags, are conditional `jmp` instructions that are meant to perform a jump by checking the flag required directly. (i.e. `jc`, `jp`, etc.)

+ Indirect flag conditional jumps
The indirect flag conditional jumps, are conditional `jmp` instructions that perform the jump based on multiple flags, or infer the condition's result based on other flags. (i.e. `jne`, `jl`, etc.)

### Instruction information
<table>
  <tr>
    <th>Opcodes</th>
    <td>0x05-0x0C, 0x26-0x2B</td>
  </tr>
  <tr>
    <th>Operand count</th>
    <td>1</td>
  </tr>
  <tr>
    <th>Allows immediate operands?</th>
    <td>Yes</td>
  </tr>
  <tr>
    <th>Allows memory operands?</th>
    <td>No</td>
  </tr>
  <tr>
    <th>Allows operand displacement?</th>
    <td>No</td>
  </tr>
  <tr>
    <th>Flags modified</th>
    <td>None</td>
  </tr>
  <tr>
    <th>Flags read</th>
    <td>OF, C, N, Z</td>
  </tr>
  <tr>
    <th>Registers modified</th>
    <td>IP</td>
  </tr>
  <tr>
    <th>Registers read</th>
    <td>SRC</td>
  </tr>
  <tr>
    <th>CPL requirement</th>
    <td>None</td>
</table>
<br>

### Conditional JMP opcode list
| Opcode | Instruction | Flag requirement | Description |
| --- | --- | --- | --- |
| 0x05 | JZ  | Z=1 |        Jump if the result is 0                                             |
| 0x06 | JNZ | Z=0 |        Jump if the result is not 0                                         |
| 0x07 | JE  | Z=1 |        Jump if the `cmp` operands are equal                                |
| 0x08 | JNE | Z=0 |        Jump if the `cmp` operands are not equal                            |
| 0x09 | JG  | N=0 |        Jump if the `cmp` first operand is greater than the second          |
| 0x0A | JGE | N=0 or Z=1 | Jump if the `cmp` first operand is greater or equal to the second   |
| 0x0B | JL  | N=1 |        Jump if the `cmp` first operand is less than the second             |
| 0x0C | JLE | N=1 or Z=1 | Jump if the `cmp` first operand is less or equal to the second      |
| 0x26 | JC  | C=1 |        Jump if the result produced a carry-out                             |
| 0x27 | JNC | C=0 |        Jump if the result did not produce a carry-out                      |
| 0x28 | JV  | OF=1 |       Jump if the result overflowed (`OF = C[32] XOR C[31]`)              |
| 0x29 | JNV | OF=0 |       Jump if the result did not overflow                                 |
| 0x2A | JP  | N=0 |        Jump if the result is positive                                      |
| 0x2B | JN  | N=1 |        Jump if the result is negative                                      |

The opcodes `0x07-0x0C` can be used after any arithmetic operation but this use case is illogical, as their intended purpose is operand comparison and therefore their only logical use is after an invocation of `cmp`.
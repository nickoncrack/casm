## Standard JMP instruction
The standard `jmp` instruction performs a jump by setting the instruction pointer to the operand.

### Instruction information
<table>
  <tr>
    <th>Opcode</th>
    <td>0x09</td>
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
    <th>RPL</th>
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
    <th>Opcode</th>
    <td>0x04</td>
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
    <th>RPL</th>
    <td>None</td>
</table>
<br>

## Encoding
Since all the `Jcc` instructions have the same opcode, the decoder fetches an additional byte containing the jump condition. The jump condition consists of the flags needed to be set to satisfy the condition and whether the result of the test should be inverted - the decoder enqueues the operation `flags & mask`, and the invert bit determines whether to invert it.

```
 7        5     4                0
+----------+-----+----+---+---+---+
| Reserved | INV | OF | C | Z | N |
+----------+-----+----+---+---+---+
```
+ `XOR` bit: if set, the instruction applies the exlusive or operation to the flags register: the set flag bits in the encoding mentioned above need to be unset. If the `XOR` bit is unset, an and operation is applied instead.


### Conditional jump instruction list
| Instruction | Flag requirement | Description |
| --- | --- | --- |
| JZ  | Z=1         | Jump if the result is 0                                             |
| JNZ | Z=0         | Jump if the result is not 0                                         |
| JE  | Z=1         | Jump if the `cmp` operands are equal                                |
| JNE | Z=0         | Jump if the `cmp` operands are not equal                            |
| JG  | N=0 and Z=0 | Jump if the `cmp` first operand is greater than the second          |
| JGE | N=0         | Jump if the `cmp` first operand is greater or equal to the second   |
| JL  | N=1         | Jump if the `cmp` first operand is less than the second             |
| JLE | N=1 or Z=1  | Jump if the `cmp` first operand is less or equal to the second      |
| JC  | C=1         | Jump if the result produced a carry-out                             |
| JNC | C=0         | Jump if the result did not produce a carry-out                      |
| JV  | OF=1        | Jump if the result overflowed (`OF = C[32] XOR C[31]`)              |
| JNV | OF=0        | Jump if the result did not overflow                                 |
| JP  | N=0         | Jump if the result is positive                                      |
| JN  | N=1         | Jump if the result is negative                                      |

The instructions that refer to arithmetic comparison can be used after any arithmetic operation but this use case is illogical, as their intended purpose is operand comparison and therefore their only logical use is after an invocation of `cmp`.
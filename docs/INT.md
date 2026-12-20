## INT instruction
The `int` instruction is used to invoke a software interrupt or an exception.

### Instruction information
<table>
  <tr>
    <th>Opcode</th>
    <td>0x13</td>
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
    <td>CPL</td>
  </tr>
  <tr>
    <th>Flags read</th>
    <td>CPL</td>
  </tr>
  <tr>
    <th>Registers modified</th>
    <td>IP, SP</td>
  </tr>
  <tr>
    <th>Registers read</th>
    <td>SRC</td>
  </tr>
  <tr>
    <th>CPL requirement</th>
    <td>Equal to the interrupt's required PL+1</td>
</table>
<br>

### Pseudocode
```lua
INT_ENTRY <- IDT[SRC] -- 0: handler address, 1: required PL

if INT_ENTRY[1] < CPL+1 then
    INT(INT_PF, E_PRIV_CPL)

PUSH(IP)
PUSHW(FLAGS)
if SRC < 0x20 then
    PUSHB(ERR_CODE)

CPL <- INT_ENTRY[1]
IP <- INT_ENTRY[0]
```

## IRET instruction
The `iret` instruction is used when an interrupt has finished execution and wants to restore the processor's state to the one before the interrupt's invocation.

### Instruction information
<table>
  <tr>
    <th>Opcode</th>
    <td>0x1B</td>
  </tr>
  <tr>
    <th>Operand count</th>
    <td>0</td>
  </tr>
  <tr>
    <th>Flags modified</th>
    <td>CPL, IF, OF, C, N, Z</td>
  </tr>
  <tr>
    <th>Flags read</th>
    <td>None</td>
  </tr>
  <tr>
    <th>Registers modified</th>
    <td>IP, SP</td>
  </tr>
  <tr>
    <th>CPL requirement</th>
    <td>None</td>
</table>
<br>

### Pseudocode
```lua
SP <- SP + 1 -- skip error code

if sp + 6 > INITIAL_STACK then
    INT(INT_OUT_OF_BOUNDS, 0)

POPW(FLAGS)
POP(IP)
```

## LIDT instruction
The `lidt` instruction is used to load an Interrupt Descriptor Table from a given address. Its required `PL` is 0.

### Instruction information
<table>
  <tr>
    <th>Opcode</th>
    <td>0x12</td>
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
    <td>CPL</td>
  </tr>
  <tr>
    <th>Registers modified</th>
    <td>None</td>
  </tr>
  <tr>
    <th>Registers read</th>
    <td>SRC</td>
  </tr>
  <tr>
    <th>CPL requirement</th>
    <td>0</td>
</table>
<br>


## CLI & STI instructions
These instructions are used for setting or clearing the `IF` flag, which controls hardware interrupts.

### Instruction information
<table>
  <tr>
    <th>Opcode</th>
    <td>0x14, 0x15</td>
  </tr>
  <tr>
    <th>Operand count</th>
    <td>0</td>
  </tr>
  <tr>
    <th>Flags modified</th>
    <td>IF</td>
  </tr>
  <tr>
    <th>Flags read</th>
    <td>None</td>
  </tr>
  <tr>
    <th>Registers modified</th>
    <td>None</td>
  </tr>
  <tr>
    <th>CPL requirement</th>
    <td>0</td>
</table>
<br>

+ `cli`: Clear interrupt flag.
+ `sti`: Set interrupt flag.
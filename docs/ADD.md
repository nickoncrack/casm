## ADD instruction
This instruction adds the source operand to the destination operand. The destination operand cannot be an immediate operand; it can only be a register or a memory operand.

### Instruction information
<table>
  <tr>
    <th>Opcode</th>
    <td>0x02</td>
  </tr>
  <tr>
    <th>Operand count</th>
    <td>2</td>
  </tr>
  <tr>
    <th>Allows immediate operands?</th>
    <td>Yes (src only)</td>
  </tr>
  <tr>
    <th>Allows memory operands?</th>
    <td>Yes</td>
  </tr>
  <tr>
    <th>Allows operand displacement?</th>
    <td>Yes</td>
  </tr>
  <tr>
    <th>Flags modified</th>
    <td>OF, C, N, Z</td>
  </tr>
  <tr>
    <th>Flags read</th>
    <td>None</td>
  </tr>
  <tr>
    <th>Registers modified</th>
    <td>DST</td>
  </tr>
  <tr>
    <th>Registers read</th>
    <td>SRC, DST</td>
  </tr>
  <tr>
    <th>CPL requirement</th>
    <td>None</td>
  </tr>
  <tr>
    <th>Execution cycles</th>
    <td>4</td>
  </tr>
</table>
<br>


### Cycles & micro-program
+ `ADD a, b`

| Operation | Cycle count |
| --- | --- |
| Fetch instruction | 1 |
| Decode instruction | 1 |
| Read `a` and `b` | 0 |
| Execute `add` | 1 |
| Write `a` | 1 |
| Update `IP` | 0 |
| Total | 4 |
<br>


### Instruction pseudocode
```lua
C[0] <- 0 -- carry
Operator+(DST, SRC):
    for i = 0 to 31:
        RES[i] <- DST[i] XOR SRC[i] XOR C[i]
        C[i+1] <- (DST[i] AND SRC[i]) OR
                  (C[i] AND (DST[i] XOR SRC[i]))


DST <- DST + SRC

if DST == 0 then SET_FLAG(F_ZERO)
if DST < 0 then SET_FLAG(F_NEGATIVE)
if C[32] == 1 then SET_FLAG(F_CARRY)
if (C[32] XOR C[31]) == 1 then SET_FLAG(F_OVERFLOW)
```
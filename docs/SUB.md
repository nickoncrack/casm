## SUB instruction

### Instruction information
<table>
  <tr>
    <th>Opcode</th>
    <td>0x0E</td>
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
    <th>RPL</th>
    <td>None</td>
</table>
<br>


### Cycles & micro-program
+ `SUB a, b`

| Operation | Cycle count |
| --- | --- |
| Fetch instruction     | 1 |
| Decode instruction    | 1 |
| Read `a` and `b`      | 0 |
| Execute `sub`         | 1 |
| Write `a`             | 0 |
| Total                 | 4 |
<br>

### Instruction pseudocode
```lua
Operator~(DST)
    for i = 0 to 31:
        RES[i] <- NOT DST[i]

Operator-(DST, SRC):
    TEMP <- ~SRC
    RES <- DST + TEMP + 1


DST <- DST - SRC

if DST == 0 then SET_FLAG(F_ZERO)
if DST < 0 then SET_FLAG(F_NEGATIVE)
if C[32] == 1 then SET_FLAG(F_CARRY)
if (C[32] XOR C[31]) == 1 then SET_FLAG(F_OVERFLOW)
```
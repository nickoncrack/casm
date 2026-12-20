## CMP instruction
The CMP instruction compares the 2 operands by subtracting the source operand from the destination operand and modifying the flags accordingly. 

### Instruction information
<table>
  <tr>
    <th>Opcode</th>
    <td>0x03</td>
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
    <td>No</td>
  </tr>
  <tr>
    <th>Allows operand displacement?</th>
    <td>No</td>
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
    <td>None</td>
  </tr>
  <tr>
    <th>Registers read</th>
    <td>SRC, DST</td>
  </tr>
  <tr>
    <th>CPL requirement</th>
    <td>None</td>
</table>
<br>

### Instruction pseudocode
```lua
TEMP <- DST - SRC
```
## CALL instruction
The `call` instruction is used to jump execution to an instruction's address and at the same time saving a return frame, such that execution can return to the callee at any point via the `ret` instruction.

## Instruction information
<table>
  <tr>
    <th>Opcode</th>
    <td>0x0F</td>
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
    <td>Yes</td>
  </tr>
  <tr>
    <th>Allows operand displacement?</th>
    <td>Yes</td>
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
    <td>IP, SP</td>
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
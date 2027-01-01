# Proposals: the grunt's matching lane

## Ledgers

- `docs/todos/rule-exceptions.tsv`: both rows of `0x052fb0` `Teleport` describe
  code that is gone; `SetSmarts` is called and the function is exact. One new
  row: `0x052fb0`, plain member access, `m_object->m_screenX` and `m_screenY`
  are assigned directly; `SetScreenX` and `SetScreenY` are two inline sites more
  and then one `operator[]` is called that retail expands.

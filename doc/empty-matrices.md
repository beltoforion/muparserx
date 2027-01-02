# Empty matrices

Conditions like `v[v>5]` may select nothing. The results follow MATLAB:

| Expression | Result |
|---|---|
| `[]`, `zeros(0)`, `5:1` | an empty matrix |
| `v[v>5]`, `find(v>5)` without a match | an empty matrix |
| `[1 2 []]` | `[1 2]` |
| `numel([])`, `sum([])`, `prod([])` | `0`, `0`, `1` |
| `any([])`, `all([])` | `false`, `true` |
| `mean([])`, `median([])`, `std([])`, `var([])` | `nan` |
| `max([])`, `min([])`, `sort([])`, `cumsum([])` | an empty matrix |
| `[]+1`, `sin([])` | an empty matrix |
| `sum(zeros(0,3))` | `[0 0 0]` |

Unlike in MATLAB `[] ? 1 : 2` is an error and `v[0]=[]` does not delete elements.

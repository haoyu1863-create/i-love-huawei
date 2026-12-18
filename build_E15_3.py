from pathlib import Path

src = Path('e15_admission_solution.cpp').read_text(encoding='utf-8')
old = '#define E15_SORT_MODE 0'
assert old in src
src = src.replace(old, '#define E15_SORT_MODE 3', 1)
Path('E15_3_solution.cpp').write_text(src, encoding='utf-8')
print('wrote E15_3_solution.cpp', len(src))

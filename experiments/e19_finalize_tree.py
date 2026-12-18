#!/usr/bin/env python3
import json
from pathlib import Path
from e19_train_tree import build_tree

rows = json.loads(Path('E19_dataset.json').read_text(encoding='utf-8'))
tree = build_tree(rows)


def cpp_expr(node, row='f'):
    if 'feature' in node:
        return f"({row}.{node['feature']} <= {node['threshold']:.17g} ? {cpp_expr(node['left'], row)} : {cpp_expr(node['right'], row)})"
    if node.get('gini', 0) <= 0.30:
        return str(node['leaf'])
    return '0'


cpp = f'''static int e19Choose(const E19Features &f) {{
    return {cpp_expr(tree)};
}}
'''
Path('E19_tree_safe.inc').write_text(cpp, encoding='utf-8')
Path('E19_tree_safe.json').write_text(json.dumps(tree, ensure_ascii=False, indent=2), encoding='utf-8')
print(cpp)

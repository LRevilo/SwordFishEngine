import os
import sys

def wrap_file(filepath):
    with open(filepath, 'r', encoding='utf-8') as f:
        content = f.read()
    
    if 'namespace SF' in content:
        return
    
    lines = content.split('\n')
    last_include = -1
    for i, line in enumerate(lines):
        if line.strip().startswith('#include') or line.strip().startswith('#pragma'):
            last_include = i
    
    if last_include == -1:
        new_content = f'namespace SF {{\n\n{content}\n\n}} // namespace SF\n'
    else:
        before = '\n'.join(lines[:last_include + 1])
        after = '\n'.join(lines[last_include + 1:])
        new_content = f'{before}\n\nnamespace SF {{\n{after}\n\n}} // namespace SF\n'
    
    with open(filepath, 'w', encoding='utf-8') as f:
        f.write(new_content)

if len(sys.argv) < 2:
    print("Drag a folder onto this script")
    input("Press Enter to exit...")
    sys.exit(1)

folder = sys.argv[1]
for root, dirs, files in os.walk(folder):
    for file in files:
        if file.endswith(('.h', '.cpp')):
            wrap_file(os.path.join(root, file))

print("Done!")
input("Press Enter to exit...")
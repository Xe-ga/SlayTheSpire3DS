"""Port-specific keys are separate from the game's relic translation tables."""
from pathlib import Path
rows={}
for line in Path('port_ui/dimensions.txt').read_text(encoding='utf8').splitlines():
    code,*fields=line.split('|')
    assert len(fields)==19 and all(fields),code
    for i in (15,16): fields[i]='A  '+fields[i]
    rows[code]=fields
rows['jpn2']=rows['jpn']
def labels(code):
    return dict(zip(rows['rus'],rows[code]))

from pathlib import Path
import csv,json
src=Path(__file__).resolve().parent
root=src.parents[1]/'Saved/Ecology'
rows=list(csv.DictReader((root/'Performance.csv').open()))
assert len(rows)==64
template=(src/'Review.html').read_text(encoding='utf-8')
(root/'Review.html').write_text(template.replace('/*METRICS*/[]',json.dumps(rows)),encoding='utf-8')

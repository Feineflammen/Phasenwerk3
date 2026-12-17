from pathlib import Path
import gzip,json,re,base64
root=Path(__file__).parent
rows=[]
for line in (root/'Phasenwerk3/routes.h').read_text(encoding='utf-8').splitlines():
 if not line.startswith('  {{{'):continue
 ins,c,fi,fo=json.loads(line.split(', //')[0].replace('{','[').replace('}',']'))
 rows.append([[[j for j in i if j<6] for i in ins],[i for i in range(6) if c&(1<<i)],fi,fo])
assert len(rows)==32
page=(root/'index.html').read_text(encoding='utf-8').replace('ROUTES_JSON',json.dumps(rows,separators=(',',':')))
extra=re.findall(r'^  \{"([^"]+)","([^"]+)",', (root/'Phasenwerk3/collection.h').read_text(encoding='utf-8'),re.M)
assert len(extra)==32
page=page.replace('EXTRA_JSON',json.dumps(extra,separators=(',',':'),ensure_ascii=False))
remote=(root/'Phasenwerk3/remote.h').read_text(encoding='utf-8')
pairs=[list(map(int,p)) for p in re.findall(r'^  \{(\d+),(\d+)\},',remote,re.M)]
assert len(pairs)==41
page=page.replace('REMOTE_JSON',json.dumps(pairs,separators=(',',':')))
marker=re.search(r'char product\[\] = "([^"]+)"', (root/'Phasenwerk3/compat.h').read_text(encoding='utf-8')).group(1)
page=page.replace('OTA_PRODUCT_JSON',json.dumps(marker))
icon=base64.b64encode((root/'art/icon.jpg').read_bytes()).decode('ascii')
page=page.replace('art/icon.jpg','data:image/jpeg;base64,'+icon)
data=gzip.compress(page.encode(),mtime=0)
(root/'Phasenwerk3/web.h').write_text('static const unsigned char webGz[]={\n'+'\n'.join(','.join(map(str,data[i:i+48]))+',' for i in range(0,len(data),48))+'\n};\n')
print(len(data),'bytes')

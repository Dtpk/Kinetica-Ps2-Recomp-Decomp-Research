#!/usr/bin/env python3
import sys, csv
addr = int(sys.argv[1], 16) if sys.argv[1].startswith('0x') else int(sys.argv[1],16)
rows=list(csv.DictReader(open('kinetica-decomp/notes/symbols.csv')))
# exact
for r in rows:
    a=int(r['addr'],16); sz=int(r['size'])
    if a==addr:
        print('EXACT',r['addr'],r['name'],r['size'],r['status'])
    elif a <= addr < a+sz:
        print('CONTAINS',r['addr'],r['name'],r['size'],'offset',hex(addr-a))

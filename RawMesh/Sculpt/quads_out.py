from manor_out import *; import json
clean(); idx=json.load(open('icons.json'))
for n,k in idx.items(): c,r=k%8,k//8; e=.002; export('Icon'+n,quad('Icon'+n,100,100,(c/8+e,1-(r+1)/8+e,(c+1)/8-e,1-r/8-e),'MapIcons'))
for n in('Boar','Monster'): export('Picture'+n,quad('Picture'+n,92,122,(0,0,1,1),'Portrait'+n))

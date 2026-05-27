import sys
data = open(r'gamemodes\tq_1.inc','rb').read()
print('size', len(data))
for enc in ('utf-8-sig','utf-8','cp1251'):
    try:
        data.decode(enc)
        print('OK', enc)
    except Exception as e:
        print('FAIL', enc, '|', e)

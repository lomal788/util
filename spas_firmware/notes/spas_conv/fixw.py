# 생성된 C 에서 ESP32 빌드(-Werror)가 막는 경고 없애기. 동작은 그대로다.
# 표가 범위를 모두 덮는 switch 는 마지막 갈래에 default 를 더한다. E1:AAB9 의 넣지 않은 한 바이트는 0 으로 둔다.
import re
L='E:/programming/python/util/spas_firmware/lib/spas_core/'
def body(s,name):
    i=re.search(r'^[\w ]+[ *]'+name+r'\([^;]*\)\n\{',s,re.M).start(); return i,s.index('\n}\n',i)
def run():
    for f,name,last,vals in [('pd_e2.c','e2_8619','case 9:',10),('pd_f6.c','f6_af21','case 5:',6),('pd_f6.c','f6_af6d','case 5:',6),('pd_f6.c','f6_af9e','case 5:',6),
      ('st_e6.c','e6_9fa1','case 13: case 14:',16),('st_e7.c','e7_9f4c','case 7:',8),('st_e7.c','e7_a270','case 5:',7),('st_e7.c','e7_ac77','case 16:',17)]:
        s=open(L+f,encoding='utf-8').read(); i,j=body(s,name); b=s[i:j]
        if last+' default:' in b: continue
        assert b.count('\t'+last)==1,(name,b.count(last))
        assert sorted(int(x) for x in re.findall(r'case (\d+):',b))==list(range(vals)),name      # 정말 모두 덮는가
        s=s[:i]+b.replace('\t'+last,'\t'+last+' default:')+s[j:]
        open(L+f,'w',encoding='utf-8',newline='\n').write(s)
    f='pd_e2.c'; s=open(L+f,encoding='utf-8').read(); s=s.replace('else k = q1[0] + a >> 1;','else k = (uint8_t)((q1[0] + a) >> 1);'); open(L+f,'w',encoding='utf-8',newline='\n').write(s)
    f='pd_e1.c'; s=open(L+f,encoding='utf-8').read(); i,j=body(s,'e1_aab9'); b=s[i:j]
    if 'f[0] = 0' not in b: b=b.replace('\te1_b9a3(','\tf[0] = 0;                                                   /* 원본은 넣지 않은 스택 바이트를 그대로 옮긴다 */\n\te1_b9a3(',1); s=s[:i]+b+s[j:]; open(L+f,'w',encoding='utf-8',newline='\n').write(s)
run()

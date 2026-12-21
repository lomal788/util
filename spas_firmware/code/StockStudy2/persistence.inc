/* Offline integration harness for the stock block-4 layout.
   m is a fresh 64 KiB fixture, copy is a disposable 32768-byte buffer.
   Scheduler readiness and clean completion are test inputs. */
static const U8 *record4(const U8 *m,const U8 *copy,U16 key){
    if(key>=101)return NULL;
    const U8 *entry=m+0xaec9+2*key;
    if(entry[0]>=36 || entry[1]>=25)return NULL;
    const U8 *at=copy+0x606+256*entry[0]+10*entry[1];
    return getbe(at)==key?at+2:NULL;
}
int follow_boot(U8 *m,const U8 *rom,const U8 *copy){
    const U8 args[16]={0};
    if(!m||!rom||!copy)return -1;
    if(peripheral_exec(m,rom,0xf8beb7,0,args,copy,-1)<0)return -2;
    m[0x2bf7]=1;
    for(int tick=0;tick<3;++tick)
        if(peripheral_exec(m,rom,0xf8bfa3,0,args,copy,-1)<0)return -3;
    if(m[0x2bf7]!=24)return -4;
    /* Deliberately strict: no invention of a winner if the mirrors differ. */
    for(U16 k=0;k<50;k++){
        const U8 *left=record4(m,copy,k),*right=record4(m,copy,(U16)(k+51));
        if(!left||!right||memcmp(left,right,8))return -5;
        memcpy(m+0xb6e7+8*k,left,8);
    }
    if(source_crc(m,0xb6e7,392)!=getbe(m+0xb86f))return -6;
    memcpy(m+0x37ac,m+0xb6e7,392);
    putbe(m+0x11f6,0x3734);
    m[0x2f0f]=6;m[0x1380]=9;m[0x1176]=1;
    return choices_vote(m+0x3200,m+0x3925);
}
static int program4(U8 *m,const U8 *rom,U8 *copy,U16 addr,U16 ptr,U16 n,const U8 *span4){
    U8 args[16]={0};
    putbe(args,ptr);putbe(args+2,n);
    m[0x35b2]=0;m[0x106]=m[0x35b0]=m[0x35b1]=128;
    int rc=peripheral_exec(m,rom,n==4?0xe2810a:0xe281cd,addr,args,copy,-1);
    if(rc<0 || (rc&255))return -1;
    if(!span4[2])return m[0x35b2]?-1:0;
    if(span4[2]>4||span4[3]!=17||m[0x35a0]!=17||
       getbe(m+0x35a2)!=getbe(span4)||memcmp(m+0x35a4,span4+4,2*span4[2]))return -2;
    return peripheral_apply(m,copy,32768)==2*span4[2]?0:-3;
}
/* One request, including both mirrors for each of the three shadow writes.
   Caller discards all mutable buffers on error. No driver, file or device IO. */
int follow_commit(U8 *m,const U8 *rom,U8 *copy){
    if(!m||!rom||!copy||!m[0x136d]||source_replicate(m)!=0)return -1;
    int changed=0;
    for(int job=1;job<=3;job++){
        if(source_replicate(m)!=0||m[0x1349]!=job)return -2;
        m[0x2bf3]=4;
        if(source_prepare(m,0))return -3;
        for(int side=0;side<2;side++){
            while(getbe(m+0x2e4d)){
                U16 id=getbe(m+0x2e51),ptr=(U16)(0xb6e7+2*getbe(m+0x2e4f));
                const U8 *old=record4(m,copy,id);
                U8 log4[24];
                unsigned page=m[0x2e54],slot=m[0x2e53];
                if(!old||page>=36||slot>=25||ptr>0xb86f)return -4;
                int result=source_step(m,old,log4);
                if(result<0)return -5;
                if(!result)continue;
                U16 at=(U16)(0x606+256*page+10*slot);
                if(getbe(copy+at-6-10*slot)!=0xf93f)return -6;
                for(int i=0;i<10;i++)if(copy[at+i]!=255)return -7;
                if(program4(m,rom,copy,(U16)(at+2),ptr,4,log4))return -8;
                putbe(m+0x3020,id);
                if(program4(m,rom,copy,at,0x3020,1,log4+12))return -9;
                ++changed;
            }
            if(source_finish(m))return -10;
        }
        m[0x2bd7]=0;
    }
    return source_replicate(m)==1?changed:-11;
}


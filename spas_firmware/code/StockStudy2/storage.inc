/* Offline snapshot model. No serial, CAN, memory-mapped I/O or flash driver.
   FD tables must be present in the caller's fixture. */
static U16 getbe(const U8 *p){return (U16)(p[0]*256+p[1]);}
static void putbe(U8 *p,U16 v){p[0]=(U8)(v>>8);p[1]=(U8)v;}

/* F6:92EF / 9A74. Idle single-frame paths. Allocation represented by dest. */
int source_frame(U8 *m,U16 id,U16 packet,U16 dest){
    if(packet>0xfff8 || dest>0xfff9 || (id!=0x7b1 && id!=0x7df))return -1;
    U8 n=m[packet];
    if(n>15)return -1;
    if(id==0x7df){
        if(m[0x2e5c])return 0;
        putbe(m+0x2e5a,n);
        if(!n || n>7)return 0;
        putbe(m+0x2e58,dest);
        if(!dest)return 0;
        m[0x2e5c]=1;
    }else{
        if(m[0x2e62])return -1;
        m[0x2e62]=1;putbe(m+0x2e74,0);putbe(m+0x2e76,n);
        if(!n || n>7)return 0;
        m[0x2e79]&=0xfc;
        putbe(m+0x2e72,dest);
        if(!dest)return 0;
    }
    while(n){--n;m[dest+n]=m[packet+1+n];}
    return 1;
}

/* F6:8894. Only the two configuration handlers. The length byte in
   the table governs admission, while each handler consumes an extra byte.
   Preserve that discrepancy. No assumption about a sender's padding. */
int source_setting(U8 *m,U16 obj,U16 access,U16 current,U8 read_error){
    if(obj>0xfff8 || current>0xfffd)return -1;
    U16 pos=getbe(m+obj),n=getbe(m+obj+2);
    if(pos>0xfffc)return -1;
    if(n<2)return 0x79;
    U8 key=m[pos];
    if(key!=0xe0 && key!=0xd1)return -1;
    const U8 *row=m+0x72e5+(key==0xe0?0:35*8);
    if(!(row[2]&access))return 0x12;
    if((row[1]&(access>>8))!=row[1])return 0x33;
    if(n!=row[7]+1)return 0x79;
    putbe(m+obj+6,1);
    if(key==0xe0){
        if(read_error)return 0x22;
        m[0x2e3c]=m[current];
        memcpy(m+0x2e3d,m+pos+1,2);
    }else memcpy(m+0x2e3c,m+pos+1,3);
    m[0x11a5]=1;return 0x78;
}
/* F6:87E6. The last staged byte is replaced before validation. */
void source_task(U8 *m,U8 finished){
    U8 *state=m+0x11a5,*status=m+0x11a8;
    switch(*state){
    case 1:*state=2;break;
    case 2:
        m[0x2e3e]=m[0x1176]!=2?0:m[0x1177]==1?1:2;
        request_config(m,m+0x2e3c,status);
        if(*status==4){*status=0;*state=3;}
        else if(*status<2 || *status>4)*state=*status=0;
        break;
    case 3:*state=4;break;
    case 4:if(finished==1)*state=5;break;
    case 5:*state=0;break;
    }
}
/* F6:BE47 and F5:8DE6. Only a three-byte request in block 4. */
int source_shadow(U8 *m,U16 dest){
    const U8 *desc=m+0x745e+4*23;
    U16 base=getbe(desc+8);
    if(dest<base || dest+3>base+getbe(desc+2) || dest>65533)return -1;
    U8 *q=m+0x2b9f+14*4;
    if(m[0x2f10] || m[0x2f0f]!=6 || (m[0x2b9d]&0x30) ||
       ((m[0x2b9e]&3) && desc[-1]) || *q || desc[1])return 0;
    *q=4;q[1]=q[3]=0;putbe(q+6,base|0xc000);putbe(q+8,0x0f00);
    putbe(q+12,0);memcpy(m+dest,m+0x137c,3);return 1;
}
/* F0:8000, word 2 in low-byte-first order, then byte stream. */
U16 source_crc(const U8 *m,U16 ptr,U16 length){
    U16 z=0;
    for(int j=-2;j<length;++j){
        U8 b=j==-2?2:j==-1?0:m[(U16)(ptr+j)];
        U8 i=(U8)(b^(z>>8));
        z=(U16)(((m[0x6c93+i]^(U8)z)<<8)|m[0x6d93+i]);
    }
    return z;
}
/* F6:8D48, 9029. Full and subrange paths for the two mirrored blocks.
   The global RAM copy is represented by its local block alias. */
int source_prepare(U8 *m,U8 mirror){
    U8 k=m[0x2bf3];
    if(k!=4 && k!=5)return -1;
    U8 *desc=m+0x745e+23*k,*q=m+0x2b9f+14*k;
    U16 n=getbe(desc+2),base=getbe(desc+(mirror?6:4)),src=getbe(desc+8);
    U16 part=getbe(q+12),start=part?getbe(q+10):0;
    if(n>1096 || n+src>65536 || start+part>n)return -1;
    if(!mirror){
        putbe(m+0x2e46,(U16)(0x2ba0+14*k));
        memcpy(m+0xb6e7,m+src,n);
        putbe(m+0xb6e7+n,source_crc(m,src,n));
        memset(m+0xb6e7+n+2,255,(6-n)&7);
        m[0x2e48]=0x80;m[0x2e45]=1;m[0x2e49]=0;
        m[0x2bf7]=m[0x2e44]=14;
    }else{
        m[0x2e48]|=m[0x2e45];m[0x2e45]|=2;m[0x2bf7]=m[0x2e44]=15;
    }
    putbe(m+0x2e4d,(U16)((part?part+7:n+9)>>3));
    putbe(m+0x2e51,(U16)((base+start)>>3));
    putbe(m+0x2e4f,(U16)((start>>3)*4));
    putbe(m+0x2e4a,(U16)((n+base+1)>>3));
    return 0;
}
void source_cursor(U8 *m){
    if(++m[0x2e53]>=25){m[0x2e53]=0;if(++m[0x2e54]>=36)m[0x2e54]=0;}
}
/* E2:810A / 81CD. In-memory trace only: offset, word count, opcode, bytes. */
static void span(U8 *trace,U16 at,const U8 *data,int n){
    while(n && getbe(data+2*n-2)==65535)--n;
    while(n && getbe(data)==65535){data+=2;at+=2;--n;}
    if(n){
        putbe(trace,at);trace[2]=(U8)n;trace[3]=0x11;
        memcpy(trace+4,data,n*2);
    }
}
/* F6:8C67 / 8CD8. Data before ID. Only the index is published on success. */
int source_record(U8 *m,U16 id,U16 ptr,U8 payload_error,U8 key_error,U8 *trace){
    U8 pg=m[0x2e54],slot=m[0x2e53],key[2];
    if(id>=379 || pg>=36 || slot>=25 || ptr>65528)return -1;
    U16 at=(U16)(0x606+pg*256+slot*10);
    memset(trace,0,24);putbe(key,id);
    span(trace,(U16)(at+2),m+ptr,4);
    if(payload_error)return 12;
    span(trace+12,at,key,1);
    U8 *index=m+0xaec9+2*id;
    index[0]=key_error?255:pg;index[1]=key_error?255:slot;
    return key_error;
}
/* F6:8EF8..8FF3. old is NULL for an absent or unreadable record.
   Caller supplies a ready page and successful completion in this model. */
int source_step(U8 *m,const U8 *old,U8 *trace){
    U16 id=getbe(m+0x2e51),offset=getbe(m+0x2e4f),remain=getbe(m+0x2e4d);
    U8 k=m[0x2bf3];
    if(!remain || offset>548 || (k!=4 && k!=5))return -1;
    U16 ptr=(U16)(0xb6e7+2*offset);
    int changed=!old || memcmp(old,m+ptr,8)!=0;
    memset(trace,0,24);
    if(changed){
        if(source_record(m,id,ptr,0,0,trace))return -1;
        source_cursor(m);
    }
    --remain;offset+=4;
    if(!remain && getbe(m+0x2bab+14*k) && id<getbe(m+0x2e4a)){
        remain=1;id=getbe(m+0x2e4a);
        U16 base=getbe(m+0x745e+23*k+(m[0x2bf7]==14?4:6));
        offset=(U16)((id-(base>>3))*4);
    }else ++id;
    putbe(m+0x2e4d,remain);putbe(m+0x2e4f,offset);putbe(m+0x2e51,id);
    return changed;
}

/* F6:9017..90E8. Called after all records in a pass have been visited. */
int source_finish(U8 *m){
    U8 k=m[0x2bf3];
    if((k!=4 && k!=5) || getbe(m+0x2e4d))return -1;
    if(m[0x2bf7]==14)return source_prepare(m,1);
    if(m[0x2bf7]!=15)return -1;
    m[0x2e48]|=m[0x2e45];
    m[0x2ba2+14*k]=m[0x2e48];
    m[0x2ba0+14*k]=0;
    m[0x2bf7]=24;return 0;
}

/* F4:9116..9188. Input is a snapshot of the caller's locals, not a packet.
   The inverse of the table used by convert() is evaluated here. */
int source_input(U8 *m,const U8 *rom,U16 frame){
    if(frame>0xffe4)return -1;
    U8 *f=m+frame;
    int raw=s16(getbe(f+1)),sign=raw<0?-1:1;
    f[3]=m[0x3405];
    putbe(f+4,(U16)((int)getbe(f+26)*((int)(f[25]^128)-128)));
    f[6]=m[0x2a61];f[7]=f[14];f[24]=(U8)sign;
    int val=route_lookup(m,s16((U16)(sign*raw*18)));
    putbe(f+1,(U16)val);putbe(f+8,(U16)(val*sign));
    putbe(f+10,0x1a20);putbe(f+12,(U16)(getbe(m+0x2a44)+1));
    return source_route(m,rom,0xbe04,(U16)(frame+3));
}
U8 source_gate(const U8 *m,U16 id){
    if(id==0x580)return m[0x2a79];
    if(id==0x47f)return (U8)(m[0x2a4b]==2 || m[0x2a4b]==3);
    return 0;
}
/* E0:8DBE -> 8D9F -> 8E7A. One call per pending / queue / vote step.
   A caller must complete the block job between successful queue calls. */
int source_replicate(U8 *m){
    if(m[0x136d]){
        m[0x1349]=0;m[0x1380]=8;m[0x136d]=0;return 0;
    }
    if(getbe(m+0x11f6)!=0x3734 || m[0x1380]!=8)return -1;
    U8 n=m[0x1349];
    if(n<3){
        if(!n && m[0x1369])return 0;
        int queued=source_shadow(m,(U16)(0x3925+3*n));
        if(queued<0)return -1;
        if(queued){if(!n)m[0x1369]=1;++m[0x1349];}
        return 0;
    }
    if(n!=3)return -1;
    U8 voted[3];
    int result=choices_vote(voted,m+0x3925);
    if(result<0)return -1;
    if(result!=5 || memcmp(voted,m+0x137c,3)){m[0x1349]=0;return 0;}
    m[0x1369]=0;m[0x1380]=4;return 1;
}

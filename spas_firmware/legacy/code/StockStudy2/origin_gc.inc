/* F6:8B47 and 8D48. No hardware operations. 'image' is immutable.
   event callback receives simulated requests, returns an injected result. */

static U8 advance_page(U8 p){return (U8)((p+1)%36);}
static int record_at(int p,int s){return 0x606+256*p+10*s;}

/* 0xff00 caches a miss. Other malformed index entries force a reverse search. */
int origin_lookup(U8 *m,const U8 *image,U16 key,OriginEvent event){
    if(key>=379)return 14;
    U8 *idx=m+0xaec9+key*2;
    if(idx[0]<36 && idx[1]<25)return 0;
    if(idx[0]==255 && !idx[1])return 13;
    int page=m[0x2e54],slot=m[0x2e53],last=m[0x2e56];
    if(page>=36 || slot>=25 || last>=36)return -1;
    for(;;){
        for(;slot>=0;--slot){
            int pos=record_at(page,slot);
            if(!event(0,pos,2,image+pos) && getbe(image+pos)==key){
                idx[0]=(U8)page;idx[1]=(U8)slot;
                return 0;
            }
        }
        if(page==last)break;
        page=(page+35)%36;slot=24;
    }
    putbe(idx,0xff00);return 13;
}
/* F8:BED7 header, two phases when activating. Commit the sequence before I/O. */
static int origin_header(U8 *m,U8 pg,int retire,OriginEvent event){
    U8 *h=m+0xb1bf+pg*6;
    int pos=0x600+256*pg,rc;
    if(retire){
        putbe(h,65535);putbe(h+4,65535);
        rc=event(1,pos+2,2,h+2);
    }else{
        putbe(h,0xf93f);
        U16 seq=getbe(m+0x34f8);
        if(seq<0x3ffe)putbe(m+0x34f8,++seq);
        putbe(h+4,seq);
        rc=event(1,pos,2,h);
        if(!rc)rc=event(1,pos+4,2,h+4);
    }
    if(rc)putbe(h,0x5002);
    return rc;
}
int origin_gc(U8 *m,const U8 *image,OriginEvent event){
    U8 *state=m+0x2bf7,*scan=m+0x2e4c,old=m[0x2e56],head=m[0x2e55];
    int rc=0;
    if(old>=36 || head>=36 || m[0x2e54]>=36 || m[0x2e53]>=25)return -1;
    if(*state==16){m[0x2e49]=0;putbe(m+0x2e46,0x2bf6);*state=17;}
    if(*state==17){
        if(!m[0x2e49]){*scan=0;m[0x2e44]=17;*state=13;return 0;}
        if(event(3,0,0,NULL))return 0;
        m[0x2e49]=0;
        rc=origin_header(m,old,1,event);
        m[0x2e56]=advance_page(old);
    }else if(*state==13){
        while(!event(4,2,0,NULL) && *scan<25 && !rc){
            int pos=record_at(old,*scan);
            U16 key=getbe(image+pos);
            if(!event(0,pos,2,image+pos) && key<379 && !origin_lookup(m,image,key,event)){
                U8 *idx=m+0xaec9+key*2;
                if(idx[0]==old && idx[1]==*scan){
                    int dest=record_at(m[0x2e54],m[0x2e53]);
                    if(event(1,dest+2,8,image+pos+2))rc=12;
                    else{
                        rc=event(1,dest,2,image+pos);
                        idx[0]=rc?255:m[0x2e54];idx[1]=rc?255:m[0x2e53];
                    }
                    source_cursor(m);
                }
            }
            ++*scan;
        }
        if(!rc && *scan<25)return 0;
        if(!rc){
            rc=origin_header(m,head,0,event);
            m[0x2e55]=advance_page(head);
            if(!rc){
                event(2,0x600+256*old,0,NULL);
                U8 *n=m+0xb1c1+6*old;
                if(getbe(n)<65534)putbe(n,(U16)(getbe(n)+1));
                m[0x2e49]=1;*state=m[0x2e44];return 0;
            }
        }
        m[0x2ba2+14*m[0x2bf3]]=m[0x2e48];
    }else return -1;
    m[getbe(m+0x2e46)]=(U8)rc;*state=24;
    return rc;
}

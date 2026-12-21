/* Post-dispatch RAM model. Each event is one distinct task boundary, not a
   claim that the tasks run synchronously. 64 KiB private RAM required. */
static unsigned panel_word(const U8 *m,unsigned p){return 256u*m[p]+m[p+1];}
static int panel_latch(U8 *m,unsigned at,unsigned pending,U8 mask){
    unsigned v=m[pending]?mask:(mask|m[at]);
    if(v!=1 && v!=2 && v!=4 && (v&0xe7))return -1; /* E4:8306 marker */
    m[at]=(U8)v;m[pending]=0;
    if(m[0x15ab]){m[0x15ab]=0;memset(m+0x15b2,0,4);}
    return 0;
}
int peripheral_panel(U8 *m,unsigned event,const U8 *payload,unsigned len){
    if(!m)return -1;
    switch(event){
    case 0x4f1:case 0x428:
        if(!payload||len!=(event==0x4f1?4u:8u))return -1;
        memcpy(m+(event==0x4f1?0x3676:0x3683),payload,len);
        choices_rx(m,(U16)event);return 0;
    case 0x88b4:choices_cluster_flags(m);return 0; /* F1:88B4 + F5:AC0A */
    case 0x9bc7:
        if(!payload||len!=3)return -1;
        choices_poll(m,payload,0);return 0; /* successful E0:9833 return */
    case 0x84fa: /* F1, only when prior branch reaches 84FA. B is live. */
        if(!payload||len!=1)return -1;
        m[0xac58]=payload[0]&0xf1;
        if(m[0xac5b]&2){
            m[0xac58]|=6;
            m[0xac53]=(m[0xac5f]>=1 && m[0xac5f]<=3)?6:7;
        }
        return 0;
    case 0xafd0: /* F5 to AFEA. Logical mode masks, not physical channel IDs. */
        if(m[0x2ce3]&32){
            if(panel_latch(m,0x15c3,0x15ad,(m[0x2ce4]&2)?1:8))return -1;
            return panel_latch(m,0x15b8,0x15ac,8);
        }
        return 0;
    case 0xa70c:{
        unsigned addr=panel_word(m,0x11f6)+0x200u;
        if(m[0x136a] && addr>65531)return -1;
        unsigned left=panel_word(m,0x2cc9);
        /* F9:8367 and F5:B127. State 2 keeps X=0100, D=1fff.
           E0:9758 is constant 1, so A753/A771 cannot be taken here. */
        if((m[0x136a]&&!m[addr])||!m[0x3500]||!m[0x34ff]){
            m[0x2cc7]=0;left=0;
        }else{
            if(m[0x2cc7]){m[0x2cc7]=0;left=0;}
            if(m[0x2cd1]==3){
                if(!m[0x3509])left=1;
                else if(!m[0x11a0])left=0;
            }
            if(m[0x2cc8]){
                left=m[0x136a]?5u*m[addr+4]:50;
                if(!left)left=1;
                m[0x11a0]=1;
            }
        }
        if(left){m[0x350a]|=1;--left;}
        else {m[0x350a]&=254;m[0x11a0]=0;}
        m[0x2cc9]=(U8)(left>>8);m[0x2cca]=(U8)left;
        return 0;
    }
    default:return -1;
    }
}


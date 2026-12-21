/* Standalone C11 interpretation of three interior paths, not function entries.
   Caller owns 64 KiB simulated RAM. Result is the next stock PC or -1. */
#include <stdint.h>
#include <string.h>
typedef uint8_t Byte;
static unsigned word_at(const Byte *m,unsigned at){return 256u*m[at]+m[at+1];}
static int signed16(unsigned v){return (int)((v&65535u)^32768u)-32768;}
static void store(Byte *m,unsigned at,unsigned v){
    m[at]=(Byte)(v>>8);m[at+1]=(Byte)v;
}
int candidate_rule(Byte *m,unsigned entry,unsigned stack4){
    if(!m)return -1;
    switch(entry){
    case 0xe79e2f:{
        unsigned angle=word_at(m,0x1bcc);
        if((angle>=0x4000 && angle<=0xc000) ||
            signed16(word_at(m,0x1bc8))<=signed16(word_at(m,0x1b82)))return 0x9e59;
        memcpy(m+0x1b84,m+0x1b44,64);
        /* F4:9B1A -> F7:82F4 -> F8:9238 */
        store(m,0x33c9,0);store(m,0x33d5,0);store(m,0x33d7,0);m[0x33c8]=1;
        return 0x9eb6;
    }
    case 0xe7a5e6:{
        Byte type=m[0x1b45];
        if(signed16(word_at(m,0x1bda))<=200 && (type==25 || type==31))
            m[0x1be8]=1;
        else if(m[0x1be8]!=1)m[0x1be8]=255;
        return 0xa638;
    }
    case 0xe683ff:{
        int denom=signed16(word_at(m,0x1b39));
        if(!denom)return -1;
        memcpy(m+0x1b33,m+0x1b37,4);
        store(m,0x1b74,word_at(m,0x1b56));store(m,0x1b7c,word_at(m,0x1b3f));
        int delta=signed16(stack4-word_at(m,0x1bf4));
        int result=delta*16384/denom+(int)word_at(m,0x1b41);
        store(m,0x1b7e,(unsigned)result);
        return 0x8485;
    }
    default:return -1;
    }
}


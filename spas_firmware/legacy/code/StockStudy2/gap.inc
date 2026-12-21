/* Generated isolated interior tests. No function-entry claim. */
static void local_block(CPU *r,U32 id,U16 *next){switch(id){
case 0xe79c8c:
    /* 9C8C */ LD(D,W(S+1));
    /* 9C8E */ CMP(D,W(S+3));
    /* 9C90 */ if(C || Z){*next=0x9c96;return;}
    *next=0x9c92;return;
case 0xe79c92:
    /* 9C92 */ B8(0x1);
    /* 9C94 */ M(S+0)=B; NZ8(B);
    *next=0x9c96;return;
case 0xe79cf7:
    /* 9CF7 */ Y=D;
    /* 9CF9 */ LD(Y,-Y);
    /* 9CFB */ D=Y;
    *next=0x9cfd;return;
case 0xe79d29:
    /* 9D29 */ B8(0x1);
    /* 9D2B */ M(0x1b43)=B; NZ8(B);
    *next=0x9d2e;return;
case 0xe79d60:
    /* 9D60 */ {*next=0x9edd;return;}
case 0xe79e2f:
    /* 9E2F */ LD(D,W(0x1bcc));
    /* 9E32 */ CMP(D,0x4000);
    /* 9E35 */ if(C){*next=0x9e3c;return;}
    *next=0x9e37;return;
case 0xe79e37:
    /* 9E37 */ CMP(D,0xc000);
    /* 9E3A */ if(C || Z){*next=0x9e59;return;}
    *next=0x9e3c;return;
case 0xe79e3c:
    /* 9E3C */ LD(D,W(0x1bc8));
    /* 9E3F */ CMP(D,W(0x1b82));
    /* 9E42 */ if(N || Z){*next=0x9e59;return;}
    *next=0x9e44;return;
case 0xe79e44:
    /* 9E44 */ LD(X,0x1b84);
    /* 9E47 */ LD(Y,0x1b44);
    /* 9E4A */ B8(0x20);
L9e4c: if(--r->budget<0)FAIL();
    /* 9E4C */ PUT(advance2(&X),W(advance2(&Y)));
    /* 9E50 */ B8(B-1); if(B)goto L9e4c;
    *next=0x9e53;return;
case 0xe79e53:
    /* 9E53 */ CALL(dec_sensor_flag);
    /* 9E57 */ {*next=0x9eb6;return;}
case 0xe79eae:
    /* 9EAE */ B8(0x1);
    /* 9EB0 */ {*next=0x9eb3;return;}
case 0xe79f03:
    /* 9F03 */ B8(0);
    *next=0x9f04;return;
case 0xe79f14:
    /* 9F14 */ switch(D){case 0:{*next=0x9f47;return;}case 2:{*next=0x9f26;return;}case 4:{*next=0x9f2a;return;}case 6:{*next=0x9f2e;return;}case 8:{*next=0x9f2a;return;}case 10:{*next=0x9f37;return;}case 12:{*next=0x9f2a;return;}case 14:{*next=0x9f2e;return;}default:FAIL();}
case 0xe79f47:
    /* 9F47 */ M(0x1bdd)=0; NZ(0);
    *next=0x9f4a;return;
case 0xe7bb15:
    /* BB15 */ LD(D,0x1bc8);
    /* BB18 */ CALL(dec_wipe_edge);
    *next=0xbb1c;return;
case 0xe698fb:
    /* 98FB */ B8(0x9);
    *next=0x98fd;return;
case 0xe6994c:
    /* 994C */ LD(X,0x1b5e);
    /* 994F */ LD(Y,0x1b52);
    /* 9952 */ {*next=0x995a;return;}
case 0xe68c59:
    /* 8C59 */ LD(D,W(0x1bcc));
    /* 8C5C */ CMP(D,W(0x1c10));
    /* 8C5F */ if(!N){*next=0x8c6d;return;}
    *next=0x8c61;return;
case 0xe7a5bd:
    /* A5BD */ {*next=0xa62a;return;}
case 0xe7a5e6:
    /* A5E6 */ LD(D,W(0x1bda));
    /* A5E9 */ CMP(D,0xc8);
    /* A5EC */ if(!N && !Z){*next=0xa5f9;return;}
    *next=0xa5ee;return;
case 0xe7a5ee:
    /* A5EE */ B8(M(0x1b45));
    /* A5F1 */ cmp8(r,B,0x19);
    /* A5F3 */ if(Z){*next=0xa623;return;}
    *next=0xa5f5;return;
case 0xe7a5f5:
    /* A5F5 */ cmp8(r,B,0x1f);
    /* A5F7 */ if(Z){*next=0xa623;return;}
    *next=0xa5f9;return;
case 0xe7a62a:
    /* A62A */ B8(M(S+0));
    /* A62C */ B8(B-1); if(B){*next=0xa635;return;}
    *next=0xa62f;return;
case 0xe7a635:
    /* A635 */ M(0x1be8)=0; NZ(0);
    *next=0xa638;return;
case 0xe7a1ec:
    /* A1EC */ switch(D){case 0:{*next=0xa260;return;}case 2:{*next=0xa1fe;return;}case 4:{*next=0xa20b;return;}case 6:{*next=0xa20d;return;}case 8:{*next=0xa22f;return;}case 10:{*next=0xa22f;return;}case 12:{*next=0xa250;return;}case 14:{*next=0xa250;return;}default:FAIL();}
case 0xe7a222:
    /* A222 */ LD(D,W(0x1ba4));
    /* A225 */ ARITH(D,-(W(S+1)));
    /* A227 */ PUT(0x1bd6,D); NZ(D);
    /* A22A */ LD(D,W(0x1ba6));
    /* A22D */ {*next=0xa21e;return;}
case 0xe7a260:
    /* A260 */ PUT(0x1bd6,W(0x1bc8));
    /* A266 */ PUT(0x1bd8,W(0x1bca));
    *next=0xa26c;return;
case 0xe7a34c:
    /* A34C */ switch(D){case 0:{*next=0xa3a7;return;}case 2:{*next=0xa35c;return;}case 4:{*next=0xa3a7;return;}case 6:{*next=0xa361;return;}case 8:{*next=0xa3a7;return;}case 10:{*next=0xa382;return;}case 12:{*next=0xa3a7;return;}default:FAIL();}
case 0xe7a35c:
    /* A35C */ LD(D,W(0x1b90));
    /* A35F */ {*next=0xa385;return;}
case 0xe7a743:
    /* A743 */ PUT(0x1bda,0); NZ(W(0x1bda));
    /* A747 */ return;
case 0xe7a7a4:
    /* A7A4 */ {*next=0xa7c8;return;}
case 0xe7a7a6:
    /* A7A6 */ LD(D,W(0x1ba2));
    /* A7A9 */ S-=2; PUT(S,D);
    /* A7AA */ LD(D,W(0x1be6));
    /* A7AD */ S-=2; PUT(S,D);
    /* A7AE */ LD(D,W(0x1b90));
    /* A7B1 */ CALL(dec_e7_a6f2);
    /* A7B5 */ S=(U16)(S+4);
    /* A7B7 */ ARITH(D,+(W(0x1bda)));
    /* A7BA */ PUT(0x1bda,D); NZ(D);
    /* A7BD */ B8(M(0x1b85));
    /* A7C0 */ cmp8(r,B,0xb);
    /* A7C2 */ if(Z){*next=0xa7c8;return;}
    *next=0xa7c4;return;
case 0xe7a7c4:
    /* A7C4 */ cmp8(r,B,0xc);
    /* A7C6 */ if(!Z){*next=0xa817;return;}
    *next=0xa7c8;return;
case 0xe7a7c8:
    /* A7C8 */ LD(D,W(0x1b96));
    /* A7CB */ S-=2; PUT(S,D);
    /* A7CC */ LD(D,0x1b92);
    *next=0xa7cf;return;
case 0xe7a82a:
    /* A82A */ {*next=0xa89d;return;}
case 0xe7a86c:
    /* A86C */ LD(D,W(0x1ba8));
    /* A86F */ S-=2; PUT(S,D);
    /* A870 */ LD(D,0x1ba4);
    /* A873 */ S-=2; PUT(S,D);
    /* A874 */ LD(D,0x1be2);
    *next=0xa877;return;
case 0xe7a88c:
    /* A88C */ LD(D,W(0x1ba2));
    /* A88F */ S-=2; PUT(S,D);
    /* A890 */ LD(D,W(0x1be6));
    *next=0xa893;return;
case 0xe683a0:
    /* 83A0 */ M(S+0)=0; NZ(0);
    *next=0x83a2;return;
case 0xe683ba:
    /* 83BA */ M(S+0)=0; NZ(0);
    *next=0x83bc;return;
case 0xe683ff:
    /* 83FF */ PUT(0x1b33,W(0x1b37));
    /* 8405 */ PUT(0x1b35,W(0x1b39));
    /* 840B */ PUT(0x1b74,W(0x1b56));
    /* 8411 */ PUT(0x1b7c,W(0x1b3f));
    /* 8417 */ LD(D,W(0x1b35));
    /* 841A */ X=(D&32768)?65535:0;
    /* 841C */ PUT(S+2,D); NZ(D);
    /* 841E */ PUT(S+0,X); NZ(X);
    /* 8420 */ LD(D,W(S+4));
    /* 8422 */ ARITH(D,-(W(0x1bf4)));
    /* 8425 */ LD(Y,0x4000);
    /* 8428 */ prod(r,1);
    /* 842A */ X=Y;
    /* 842C */ Y=(U16)(S+0);
    /* 842E */ library(r,0x4ed4); if(r->error)return;
    /* 8431 */ ARITH(D,+(W(0x1b41)));
    /* 8434 */ PUT(0x1b7e,D); NZ(D);
    /* 8437 */ {*next=0x8485;return;}
case 0xe6851b:
    /* 851B */ B8(0x1);
    /* 851D */ {*next=0x8520;return;}
case 0xe68797:
    /* 8797 */ LD(D,0x7fff);
    /* 879A */ PUT(S+22,D); NZ(D);
    /* 879D */ A8(0);
    /* 879E */ B8(0);
    /* 879F */ PUT(S+20,D); NZ(D);
    /* 87A2 */ {*next=0x87b1;return;}
case 0xe68d31:
    /* 8D31 */ LD(D,W(S+8));
    /* 8D33 */ if(!Z){*next=0x8d3a;return;}
    *next=0x8d35;return;
case 0xe68d35:
    /* 8D35 */ PUT(S+8,0); NZ(W(S+8));
    /* 8D38 */ {*next=0x8d59;return;}
case 0xe68d3a:
    /* 8D3A */ LD(D,0x4000);
    /* 8D3D */ {*next=0x8d57;return;}
case 0xe69219:
    /* 9219 */ B8(0xa);
    *next=0x921b;return;
case 0xe692b5:
    /* 92B5 */ if(!B){*next=0x92bc;return;}
    *next=0x92b8;return;
case 0xe692b8:
    /* 92B8 */ B8(0x1);
    /* 92BA */ {*next=0x92bd;return;}
case 0xe692dd:
    /* 92DD */ if(!B){*next=0x92e4;return;}
    *next=0x92e0;return;
case 0xe692e0:
    /* 92E0 */ B8(0x1);
    /* 92E2 */ {*next=0x92e5;return;}
case 0xe69423:
    /* 9423 */ if(!B){*next=0x942a;return;}
    *next=0x9426;return;
case 0xe69426:
    /* 9426 */ B8(0x1);
    /* 9428 */ {*next=0x942b;return;}
case 0xe6944b:
    /* 944B */ if(!B){*next=0x9452;return;}
    *next=0x944e;return;
case 0xe6944e:
    /* 944E */ B8(0x1);
    /* 9450 */ {*next=0x9453;return;}
case 0xe6945a:
    /* 945A */ LD(D,W(S+12));
    /* 945C */ CALL(dec_e6_8651);
    /* 9460 */ PUT(S+1,D); NZ(D);
    /* 9462 */ CMP(D,W(0x1bf4));
    /* 9465 */ if(N || Z){*next=0x9481;return;}
    *next=0x9467;return;
case 0xe69467:
    /* 9467 */ PUT(0x1b68,W(0x1b56));
    /* 946D */ LD(D,W(0x1bf4));
    /* 9470 */ PUT(0x1b6e,D); NZ(D);
    /* 9473 */ PUT(0x1b80,D); NZ(D);
    /* 9476 */ B8(M(S+11));
    /* 9478 */ M(--S)=B;
    /* 9479 */ LD(D,W(S+2));
    /* 947B */ CALL(dec_e6_958c);
    /* 947F */ S=(U16)(S+1);
    *next=0x9481;return;
case 0xe695e5:
    /* 95E5 */ B8(0x1);
    *next=0x95e7;return;
case 0xe695f1:
    /* 95F1 */ {*next=0x96ad;return;}
case 0xe69620:
    /* 9620 */ B8(0x1);
    *next=0x9622;return;
case 0xe69627:
    /* 9627 */ CALL(dec_e6_882d);
    /* 962B */ PUT(S+2,D); NZ(D);
    /* 962D */ PUT(0x1b50,D); NZ(D);
    /* 9630 */ CALL(dec_helpers);
    /* 9634 */ B8(M(S+10));
    /* 9636 */ B8(B-1);
    /* 9637 */ if(Z){*next=0x96ad;return;}
    *next=0x9639;return;
case 0xe6969f:
    /* 969F */ CMP(D,W(S+5));
    /* 96A1 */ if(!N){*next=0x96b6;return;}
    *next=0x96a3;return;
case 0xe696a3:
    /* 96A3 */ PUT(0x1b50,W(0x1bf4));
    /* 96A9 */ CALL(dec_helpers);
    /* 96AD */ B8(0x1);
    /* 96AF */ M(0x1b44)=B; NZ8(B);
    /* 96B2 */ CALL(dec_e6_9523);
    *next=0x96b6;return;
case 0xe7a933:
    /* A933 */ if(D){*next=0xa93b;return;}
    *next=0xa936;return;
case 0xe7a936:
    /* A936 */ PUT(S+8,0); NZ(W(S+8));
    /* A939 */ {*next=0xa9b5;return;}
case 0xe7a93b:
    /* A93B */ LD(D,0x4000);
    /* A93E */ PUT(S+8,D); NZ(D);
    /* A940 */ {*next=0xa9b5;return;}
case 0xe7ab57:
    /* AB57 */ switch(D){case 0:{*next=0xabf5;return;}case 2:{*next=0xabf5;return;}case 4:{*next=0xabf5;return;}case 6:{*next=0xabf5;return;}case 8:{*next=0xabf5;return;}case 10:{*next=0xabf5;return;}case 12:{*next=0xabf5;return;}case 14:{*next=0xabf5;return;}case 16:{*next=0xabf5;return;}case 18:{*next=0xabf5;return;}case 20:{*next=0xabf5;return;}case 22:{*next=0xabf5;return;}case 24:{*next=0xabf5;return;}case 26:{*next=0xab99;return;}case 28:{*next=0xabf5;return;}case 30:{*next=0xabed;return;}case 32:{*next=0xabf5;return;}case 34:{*next=0xabf5;return;}case 36:{*next=0xabf5;return;}case 38:{*next=0xabf5;return;}case 40:{*next=0xabf5;return;}case 42:{*next=0xabf5;return;}case 44:{*next=0xabf5;return;}case 46:{*next=0xabf5;return;}case 48:{*next=0xabf5;return;}case 50:{*next=0xab99;return;}case 52:{*next=0xabf5;return;}case 54:{*next=0xabf5;return;}case 56:{*next=0xabf5;return;}case 58:{*next=0xabf5;return;}case 60:{*next=0xabf5;return;}case 62:{*next=0xabf5;return;}default:FAIL();}
case 0xe7ad1d:
    /* AD1D */ switch(D){case 0:{*next=0xad41;return;}case 2:{*next=0xad68;return;}case 4:{*next=0xad45;return;}case 6:{*next=0xad68;return;}case 8:{*next=0xad49;return;}case 10:{*next=0xad68;return;}case 12:{*next=0xad4d;return;}case 14:{*next=0xad68;return;}case 16:{*next=0xad51;return;}case 18:{*next=0xad68;return;}case 20:{*next=0xad55;return;}case 22:{*next=0xad68;return;}case 24:{*next=0xad59;return;}case 26:{*next=0xad68;return;}case 28:{*next=0xad5d;return;}case 30:{*next=0xad68;return;}case 32:{*next=0xad61;return;}default:FAIL();}
case 0xe7ad41:
    /* AD41 */ B8(0xe);
    /* AD43 */ {*next=0xad63;return;}
case 0xe7ad45:
    /* AD45 */ B8(0x10);
    /* AD47 */ {*next=0xad63;return;}
case 0xe7ad4d:
    /* AD4D */ B8(0x14);
    /* AD4F */ {*next=0xad63;return;}
case 0xe7ad5d:
    /* AD5D */ B8(0x1c);
    /* AD5F */ {*next=0xad63;return;}
case 0xe7b00d:
    /* B00D */ ++X; NZ(X);
    *next=0xb00e;return;
case 0xe7b030:
    /* B030 */ ++X; NZ(X);
    *next=0xb031;return;
case 0xe7b2c2:
    /* B2C2 */ A8(0);
    /* B2C3 */ B8(0);
    /* B2C4 */ PUT(Y+0,D); NZ(D);
    /* B2C6 */ PUT(Y+2,D); NZ(D);
    /* B2C8 */ LD(Y,W(S+6));
    /* B2CA */ PUT(Y+0,D); NZ(D);
    /* B2CC */ PUT(Y+2,D); NZ(D);
    /* B2CE */ PUT(Y+4,0); NZ(W(Y+4));
    /* B2D1 */ {*next=0xb2e5;return;}
default:FAIL();}}
int gap_test(U8 *m,const U8 *rom,U32 id,U16 value,U16 *result){
    CPU cpu={m,rom,value,0,0x3100,0x3f00,0,0,0,0,150000,NULL,-1},*r=&cpu;
    result[0]=0;local_block(r,id,result);
    result[1]=D;result[2]=X;result[3]=Y;result[4]=S;return r->error;
}

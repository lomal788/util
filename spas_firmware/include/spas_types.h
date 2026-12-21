/* 공통 타입과 Cosmic 키워드 매크로.
 * Cosmic CXS12X 빌드와 Ghidra 헤더 파싱(tools/ghidra/SpasImportHeaders.java)이 함께 쓴다.
 * Ghidra 는 -D__GHIDRA__ 로 파싱하고, Cosmic 전용 키워드는 빈 매크로가 된다.
 * Cosmic 에서 int 는 2바이트다. Ghidra 파싱은 -Dint=short 로 맞추므로 "short int", "long int" 는 쓰지 않는다.
 */
#ifndef SPAS_TYPES_H
#define SPAS_TYPES_H

typedef unsigned char  u8;
typedef signed char    s8;
typedef unsigned short u16;
typedef signed short   s16;
typedef unsigned long  u32;
typedef signed long    s32;

#ifdef __GHIDRA__
#define FAR
#define NEAR
#define INTERRUPT
#define DIRECT
#else
#define FAR       @far
#define NEAR      @near
#define INTERRUPT @interrupt
#define DIRECT    @dir
#endif

#endif /* SPAS_TYPES_H */

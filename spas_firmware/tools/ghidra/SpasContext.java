// 페이지 레지스터 문맥값 공용 도우미. GhidraScript 가 아니라서 스크립트 목록에는 나오지 않는다.
// SpasSetup(새 프로젝트)과 SpasPageContext(기존 프로젝트)가 같은 기본값을 쓰도록 여기 둔다.
//
// 값은 에뮬레이터로 리셋부터 main 이후까지 실행해서 확인했다(notes/design.md 3.1).
//  - PPAGE: 페이지 창(0x8000~0xBFFF) 코드는 자기 페이지 번호. 고정 페이지 FD/FF 는 호출자에 따라 달라서 지정하지 않는다.
//  - RPAGE=FD, EPAGE=FE: 부트로더 시작 코드와 앱 시작 코드(CDD1, 설정 표 FD:7C3D-7C3E) 모두 이 값이다.
//  - GPAGE: 앱 0F, 부트로더 7F. Cosmic 컴파일러는 G 명령마다 앞에서 GPAGE 를 쓰고 끝나면 기본값으로 되돌린다
//    (앱 `MOVB #$0F,$0010`, 부트로더 `MOVB #$7F,$0010`). 앱 시작 코드의 복사 표 GPAGE 가 0F 라 main 진입 때도 0F 다.
//  - 부트로더 구역: FE 페이지 7F8000-7FBFFF, FF 페이지 상위 7FE000-7FFFFF.
import java.math.BigInteger;

import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.Program;
import ghidra.program.model.listing.ProgramContext;

public class SpasContext {

	public static final int GPAGE_APP = 0x0F;
	public static final int GPAGE_BOOT = 0x7F;

	/** 부트로더 코드 구역(글로벌 주소) */
	public static boolean isBoot(long g) {
		return (g >= 0x7F8000 && g < 0x7FC000) || (g >= 0x7FE000 && g < 0x800000);
	}

	public static int defaultGpage(long g) {
		return isBoot(g) ? GPAGE_BOOT : GPAGE_APP;
	}

	static int[] pflashPages() {
		int[] p = new int[24];
		int n = 0;
		for (int pg = 0xE0; pg <= 0xE7; pg++) p[n++] = pg;
		for (int pg = 0xF0; pg <= 0xFF; pg++) p[n++] = pg;
		return p;
	}

	static long pageBase(int page) {
		return 0x400000L | ((long) page << 14);
	}

	static void set(ProgramContext ctx, Register r, AddressSpace sp, long s, long e, int v) throws Exception {
		ctx.setValue(r, sp.getAddress(s), sp.getAddress(e), BigInteger.valueOf(v));
	}

	/** 모든 P-Flash 페이지에 기본 문맥값을 넣는다 */
	public static void setDefaults(Program program) throws Exception {
		ProgramContext ctx = program.getProgramContext();
		AddressSpace sp = program.getAddressFactory().getDefaultAddressSpace();
		Register ppage = program.getRegister("PPAGE");
		Register rpage = program.getRegister("RPAGE");
		Register epage = program.getRegister("EPAGE");
		Register gpage = program.getRegister("GPAGE");
		for (int pg : pflashPages()) {
			long s = pageBase(pg);
			long e = s + 0x3FFF;
			if (pg != 0xFD && pg != 0xFF) set(ctx, ppage, sp, s, e, pg);
			set(ctx, rpage, sp, s, e, 0xFD);
			set(ctx, epage, sp, s, e, 0xFE);
			if (pg == 0xFE) {
				set(ctx, gpage, sp, s, s + 0x3FFF, GPAGE_BOOT);
			}
			else if (pg == 0xFF) {
				set(ctx, gpage, sp, s, s + 0x1FFF, GPAGE_APP);        // FF:C000-DFFF 앱
				set(ctx, gpage, sp, s + 0x2000, e, GPAGE_BOOT);       // FF:E000-FFFF 부트로더
			}
			else {
				set(ctx, gpage, sp, s, e, GPAGE_APP);
			}
		}
	}

	public static Address addr(Program program, long g) {
		return program.getAddressFactory().getDefaultAddressSpace().getAddress(g);
	}
}

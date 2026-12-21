// SPAS 스크립트 공용 도우미. GhidraScript 가 아니라서 스크립트 목록에는 나오지 않는다.
import java.io.File;

import ghidra.app.script.GhidraScript;

public class SpasPaths {

	/** 스크립트 위치(tools/ghidra)에서 두 단계 위가 spas_firmware */
	public static File root(GhidraScript script) {
		return script.getSourceFile().getParentFile().getFile(false).getParentFile().getParentFile();
	}

	/** 글로벌 주소의 CPU 로컬 표기. P-Flash 는 "페이지:주소", 그 밖은 빈 문자열 */
	public static String local(long g) {
		boolean pflash = (g >= 0x780000 && g < 0x7A0000) || (g >= 0x7C0000 && g < 0x800000);
		if (!pflash) return "";
		int page = (int) ((g >> 14) & 0xFF);
		int off = (int) (g & 0x3FFF);
		int cpu = page == 0xFD ? 0x4000 + off : page == 0xFF ? 0xC000 + off : 0x8000 + off;
		return String.format("%02X:%04X", page, cpu);
	}
}

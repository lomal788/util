// Ghidra 에서 사람이 붙인 이름을 config/symbols.csv 로 내보낸다.
// 이름은 Ghidra 에서 고치고 이 스크립트로 내보낸다. csv 는 git 으로 관리하고, 프로젝트를 다시 만들 때
// SpasImportSymbols.java 가 되돌려 넣는다.
//
// 대상: 전역 네임스페이스의 기본(primary) 심볼 중 출처가 USER_DEFINED 인 것.
// 자동 생성 이름(FUN_, DAT_, 벡터 라벨, 언어 정의의 VECTOR_·레지스터 이름)은 내보내지 않는다.
// 열: address(글로벌 16진수), local(페이지:CPU 주소, P-Flash 만), kind(func/data/label), name
// 인자(선택): 출력 파일 경로. 없으면 <spas_firmware>/config/symbols.csv
//@category SPAS
import java.io.File;
import java.io.PrintWriter;
import java.nio.charset.StandardCharsets;

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolIterator;
import ghidra.program.model.symbol.SymbolType;

public class SpasExportSymbols extends GhidraScript {

	@Override
	protected void run() throws Exception {
		File out = getScriptArgs().length > 0 ? new File(getScriptArgs()[0]) : new File(SpasPaths.root(this), "config/symbols.csv");
		out.getParentFile().mkdirs();
		int n = 0;
		try (PrintWriter w = new PrintWriter(out, StandardCharsets.UTF_8)) {
			w.print("address,local,kind,name\n");
			SymbolIterator it = currentProgram.getSymbolTable().getPrimarySymbolIterator(true);
			while (it.hasNext()) {
				Symbol s = it.next();
				if (s.getSource() != SourceType.USER_DEFINED) continue;
				if (!s.isGlobal() || s.isExternal()) continue;
				SymbolType t = s.getSymbolType();
				if (t != SymbolType.FUNCTION && t != SymbolType.LABEL) continue;
				Address a = s.getAddress();
				if (!a.isMemoryAddress()) continue;
				w.print(String.format("%06X,%s,%s,%s\n", a.getOffset(), SpasPaths.local(a.getOffset()), kind(s), s.getName()));
				n++;
			}
		}
		println("exported " + n + " symbols to " + out);
	}

	String kind(Symbol s) {
		if (s.getSymbolType() == SymbolType.FUNCTION) return "func";
		Function f = getFunctionAt(s.getAddress());
		if (f != null) return "func";
		Data d = getDataAt(s.getAddress());
		return d != null && d.isDefined() ? "data" : "label";
	}
}

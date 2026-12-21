// Ghidra 에서 사람이 붙인 이름을 config/symbols.csv 로 내보낸다.
// 이름은 Ghidra 에서 고치고 이 스크립트로 내보낸다. csv 는 git 으로 관리하고, 프로젝트를 다시 만들 때
// SpasImportSymbols.java 가 되돌려 넣는다.
//
// 대상: 전역 네임스페이스의 기본(primary) 심볼 중 출처가 USER_DEFINED 인 것.
// 자동 생성 이름(FUN_, DAT_, 벡터 라벨, 언어 정의의 VECTOR_·레지스터 이름)은 내보내지 않는다.
// 열: address(글로벌 16진수), local(페이지:CPU 주소, P-Flash 만), kind(func/data/label), name, source
//  - 기존 csv 에 같은 주소·같은 이름의 행이 있으면 그 행의 kind 와 source 를 유지한다.
//  - 새 이름이나 Ghidra 에서 바꾼 이름은 source 가 ghidra 다.
//  - Ghidra 에 없는 csv 행은 빠진다. 빠진 행은 로그에 출력한다.
// 함수 경계도 build/functions.csv 로 내보낸다(tools/legacy_names.py 의 검증용).
// 인자(선택): 0 = symbols.csv 경로, 1 = functions.csv 경로
//@category SPAS
import java.io.File;
import java.io.PrintWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Map;
import java.util.Set;

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressRange;
import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolIterator;
import ghidra.program.model.symbol.SymbolType;

public class SpasExportSymbols extends GhidraScript {

	@Override
	protected void run() throws Exception {
		String[] args = getScriptArgs();
		File root = SpasPaths.root(this);
		File out = args.length > 0 ? new File(args[0]) : new File(root, "config/symbols.csv");
		File funcsOut = args.length > 1 ? new File(args[1]) : new File(root, "build/functions.csv");

		// 기존 행: 주소 → {kind, name, source}
		Map<String, String[]> old = new HashMap<>();
		if (out.isFile()) {
			for (String line : Files.readAllLines(out.toPath(), StandardCharsets.UTF_8)) {
				String[] c = line.split(",", -1);
				if (c.length < 4 || c[0].equals("address") || line.startsWith("#")) continue;
				old.put(c[0].trim().toUpperCase(), new String[] { c[2].trim(), c[3].trim(), c.length > 4 ? c[4].trim() : "" });
			}
		}

		out.getParentFile().mkdirs();
		int n = 0;
		Set<String> written = new HashSet<>();
		try (PrintWriter w = new PrintWriter(out, StandardCharsets.UTF_8)) {
			w.print("address,local,kind,name,source\n");
			SymbolIterator it = currentProgram.getSymbolTable().getPrimarySymbolIterator(true);
			while (it.hasNext()) {
				Symbol s = it.next();
				if (s.getSource() != SourceType.USER_DEFINED) continue;
				if (!s.isGlobal() || s.isExternal()) continue;
				SymbolType t = s.getSymbolType();
				if (t != SymbolType.FUNCTION && t != SymbolType.LABEL) continue;
				Address a = s.getAddress();
				if (!a.isMemoryAddress()) continue;
				String addr = String.format("%06X", a.getOffset());
				String[] o = old.get(addr);
				boolean same = o != null && o[1].equals(s.getName());
				String kind = same && !o[0].isEmpty() ? o[0] : kind(s);
				String source = same && !o[2].isEmpty() ? o[2] : "ghidra";
				w.print(String.format("%s,%s,%s,%s,%s\n", addr, SpasPaths.local(a.getOffset()), kind, s.getName(), source));
				written.add(addr + "," + s.getName());
				n++;
			}
		}
		println("exported " + n + " symbols to " + out);
		for (Map.Entry<String, String[]> e : old.entrySet()) {
			if (!written.contains(e.getKey() + "," + e.getValue()[1])) {
				println("dropped (not in Ghidra): " + e.getKey() + " " + e.getValue()[1] + " (" + e.getValue()[2] + ")");
			}
		}

		funcsOut.getParentFile().mkdirs();
		int f = 0;
		try (PrintWriter w = new PrintWriter(funcsOut, StandardCharsets.UTF_8)) {
			w.print("entry,start,end,name\n");
			FunctionIterator fi = currentProgram.getFunctionManager().getFunctions(true);
			while (fi.hasNext()) {
				Function fn = fi.next();
				for (AddressRange r : fn.getBody()) {
					w.print(String.format("%06X,%06X,%06X,%s\n", fn.getEntryPoint().getOffset(), r.getMinAddress().getOffset(), r.getMaxAddress().getOffset(), fn.getName()));
				}
				f++;
			}
			// 끝까지 썼다는 표시. tools/legacy_names.py 가 이 줄이 없으면 잘린 파일로 보고 멈춘다.
			w.print("# complete " + f + " functions\n");
		}
		println("exported " + f + " function bodies to " + funcsOut);
	}

	String kind(Symbol s) {
		if (s.getSymbolType() == SymbolType.FUNCTION) return "func";
		Function f = getFunctionAt(s.getAddress());
		if (f != null) return "func";
		Data d = getDataAt(s.getAddress());
		return d != null && d.isDefined() ? "data" : "label";
	}
}

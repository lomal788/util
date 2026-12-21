// config/symbols.csv 의 이름을 Ghidra 에 넣는다. 프로젝트를 다시 만든 뒤 이름을 복원하는 용도다.
//  - func: 그 주소에 함수가 없으면 디스어셈블하고 함수를 만든 뒤 이름을 붙인다.
//  - data, label: 그 주소의 기본 라벨로 붙인다. 데이터 타입은 include/*.h 에서 정한다(SpasImportHeaders.java).
// csv 에 없는 기존 이름은 건드리지 않는다.
// Ghidra 에서 사람이 붙인 이름(USER_DEFINED)이 csv 와 다르면 Ghidra 쪽을 유지하고 목록으로 출력한다.
// func 주소가 다른 함수의 중간이면 함수를 만들지 않는다(함수를 쪼개지 않는다).
// 인자(선택): 입력 파일 경로. 없으면 <spas_firmware>/config/symbols.csv
//@category SPAS
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.List;

import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;

public class SpasImportSymbols extends GhidraScript {

	@Override
	protected void run() throws Exception {
		File in = getScriptArgs().length > 0 ? new File(getScriptArgs()[0]) : new File(SpasPaths.root(this), "config/symbols.csv");
		if (!in.isFile()) {
			println("no symbols file: " + in);
			return;
		}
		List<String> lines = Files.readAllLines(in.toPath(), StandardCharsets.UTF_8);
		int funcs = 0, labels = 0, same = 0, failed = 0;
		List<String> kept = new ArrayList<>();
		for (int i = 1; i < lines.size(); i++) {
			String line = lines.get(i).trim();
			if (line.isEmpty() || line.startsWith("#")) continue;
			String[] c = line.split(",", -1);
			if (c.length < 4) {
				printerr("line " + (i + 1) + ": expected 4 columns: " + line);
				failed++;
				continue;
			}
			Address a = toAddr(Long.parseLong(c[0].trim(), 16));
			String kind = c[2].trim(), name = c[3].trim();
			Symbol cur = getSymbolAt(a);
			if (cur != null && cur.getName().equals(name) && cur.getSource() != SourceType.DEFAULT) {
				same++;
				continue;
			}
			if (cur != null && cur.getSource() == SourceType.USER_DEFINED) {
				kept.add(c[0].trim() + " ghidra=" + cur.getName() + " csv=" + name);
				continue;
			}
			if (kind.equals("func")) {
				Function inside = getFunctionContaining(a);
				if (inside != null && !inside.getEntryPoint().equals(a)) {
					printerr("line " + (i + 1) + ": " + a + " is inside " + inside.getName() + ", not creating " + name);
					failed++;
					continue;
				}
				Function f = ensureFunction(a);
				if (f == null) {
					printerr("line " + (i + 1) + ": cannot create function at " + a + " for " + name);
					failed++;
					continue;
				}
				f.setName(name, SourceType.USER_DEFINED);
				funcs++;
			}
			else {
				createLabel(a, name, true, SourceType.USER_DEFINED);
				labels++;
			}
		}
		println(String.format("imported from %s: functions %d, labels %d, unchanged %d, kept ghidra name %d, failed %d", in, funcs, labels, same, kept.size(), failed));
		for (String k : kept) println("kept ghidra name: " + k);
	}

	Function ensureFunction(Address a) throws Exception {
		Function f = getFunctionAt(a);
		if (f != null) return f;
		if (getInstructionAt(a) == null) {
			if (getInstructionContaining(a) != null) return null;
			clearListing(a);
			new DisassembleCommand(a, null, true).applyTo(currentProgram, monitor);
		}
		if (getInstructionAt(a) == null) return null;
		new CreateFunctionCmd(a).applyTo(currentProgram, monitor);
		return getFunctionAt(a);
	}
}

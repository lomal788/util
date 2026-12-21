// config/symbols.csv 의 이름을 Ghidra 에 넣는다. 프로젝트를 다시 만든 뒤 이름을 복원하는 용도다.
//  - func: 그 주소에 함수가 없으면 디스어셈블하고 함수를 만든 뒤 이름을 붙인다.
//  - data, label: 그 주소의 기본 라벨로 붙인다. 데이터 타입은 include/*.h 에서 정한다(SpasImportHeaders.java).
// csv 에 없는 기존 이름은 건드리지 않는다.
// 인자(선택): 입력 파일 경로. 없으면 <spas_firmware>/config/symbols.csv
//@category SPAS
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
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
			if (kind.equals("func")) {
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
		println(String.format("imported from %s: functions %d, labels %d, unchanged %d, failed %d", in, funcs, labels, same, failed));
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

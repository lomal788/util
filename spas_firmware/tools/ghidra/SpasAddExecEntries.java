// 에뮬레이터가 실행했지만 Ghidra 가 디스어셈블하지 않은 주소를 디스어셈블 진입점으로 넣는다.
// 입력: build/emu/exec_gaps.csv (address,entry). tools/emu/check_lengths.py 의 세 번째 인자로 만든다.
//   인자(선택): 0 = 입력 csv(spas_firmware 기준 경로), 1 = 결과 csv. 예: build/emu/run_can_gaps.csv build/ghidra_exec_entries_can.csv
//   entry=1 은 호출(BSR/JSR/CALL)이나 인터럽트로 들어간 주소다. 함수에 속하지 않으면 함수를 만든다.
// 실행한 주소라서 명령 경계가 맞다.
//  - 다른 명령의 중간이면 바꾸지 않고 conflict 로 남긴다.
//  - 분석기가 만든 데이터(ushort 등)가 막고 있으면, 그 주소부터 8바이트 안의 데이터만 지우고 다시 디스어셈블한다
//    (cleared_data). 실행 증거가 데이터 추정보다 강하다.
// 결과: build/ghidra_exec_entries.csv (address,entry,result,cleared)
//   result = disassembled | already_code | conflict | failed, 함수를 만들면 +function
//@category SPAS
import java.io.File;
import java.io.PrintWriter;
import java.nio.file.Files;
import java.util.List;

import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSet;
import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.Listing;

public class SpasAddExecEntries extends GhidraScript {

	/** [s, e] 와 겹치는 첫 정의된 데이터 */
	static Data firstDefinedData(Listing listing, Address s, Address e) {
		for (Address x = s; x.compareTo(e) <= 0; x = x.next()) {
			Data d = listing.getDataContaining(x);
			if (d != null && d.isDefined()) return d;
		}
		return null;
	}

	@Override
	protected void run() throws Exception {
		File root = SpasPaths.root(this);
		String[] args = getScriptArgs();
		File in = new File(root, args.length > 0 ? args[0] : "build/emu/exec_gaps.csv");
		List<String> lines = Files.readAllLines(in.toPath());
		Listing listing = currentProgram.getListing();
		int dis = 0, already = 0, conflict = 0, failed = 0, funcs = 0, clearedData = 0;
		long before = listing.getNumInstructions();
		File outFile = new File(root, args.length > 1 ? args[1] : "build/ghidra_exec_entries.csv");
		try (PrintWriter out = new PrintWriter(outFile, "UTF-8")) {
			out.println("address,entry,result,cleared");
			for (String ln : lines.subList(1, lines.size())) {
				String[] f = ln.trim().split(",");
				if (f.length < 2) continue;
				Address a = SpasContext.addr(currentProgram, Long.parseLong(f[0], 16));
				boolean entry = f[1].equals("1");
				String result;
				Instruction ins = listing.getInstructionAt(a);
				Instruction inside = listing.getInstructionContaining(a);
				StringBuilder cleared = new StringBuilder();
				if (ins != null) {
					result = "already_code";   // 앞선 진입점에서 흐름을 따라 이미 디스어셈블됨
					already++;
				}
				else if (inside != null) {
					result = "conflict";       // 다른 명령의 중간
					conflict++;
				}
				else {
					for (int attempt = 0; attempt < 6 && listing.getInstructionAt(a) == null; attempt++) {
						DisassembleCommand cmd = new DisassembleCommand(a, null, true);
						cmd.applyTo(currentProgram, monitor);
						if (listing.getInstructionAt(a) != null) break;
						Data d = firstDefinedData(listing, a, a.add(7));
						if (d == null) break;
						cleared.append(String.format("%06X ", d.getMinAddress().getOffset()));
						listing.clearCodeUnits(d.getMinAddress(), d.getMaxAddress(), false);
						clearedData++;
					}
					if (listing.getInstructionAt(a) != null) {
						result = "disassembled";
						dis++;
						currentProgram.getBookmarkManager().removeBookmarks(new AddressSet(a, a.add(7)), "Error", monitor);
					}
					else {
						result = "failed";
						failed++;
					}
				}
				if (entry && listing.getInstructionAt(a) != null) {
					Function fn = getFunctionContaining(a);
					if (fn == null) {
						if (createFunction(a, null) != null) {
							result += "+function";
							funcs++;
						}
					}
				}
				out.println(f[0] + "," + f[1] + "," + result + "," + cleared.toString().trim());
			}
		}
		long after = listing.getNumInstructions();
		println("exec entries: disassembled " + dis + ", already code " + already + ", conflict " + conflict + ", failed "
			+ failed + ", functions " + funcs + ", cleared data units " + clearedData + "; instructions " + before + " -> " + after + " -> " + outFile);
	}
}

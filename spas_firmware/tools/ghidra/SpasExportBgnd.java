// BGND(0x00) 명령을 모두 목록으로 내보낸다. 데이터로 단정하지 않고 코드 안의 위치와 들어오는 경로를 적는다.
// 출력: build/bgnd.csv
//   address, local(페이지:주소), function(속한 함수, 없으면 빈칸), fall_from(바로 앞 명령이 흘러 들어오면 그 주소),
//   prev_mnemonic, flow_refs(분기·호출로 들어오는 주소들), data_refs(포인터·벡터 등으로 가리키는 주소들),
//   zero_run(이 주소부터 이어지는 0x00 바이트 수), next_mnemonic
// 분류는 tools/emu/bgnd_report.py 가 한다.
//@category SPAS
import java.io.File;
import java.io.PrintWriter;

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.listing.Listing;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.symbol.Reference;

public class SpasExportBgnd extends GhidraScript {

	@Override
	protected void run() throws Exception {
		Listing listing = currentProgram.getListing();
		Memory mem = currentProgram.getMemory();
		File out = new File(SpasPaths.root(this), "build/bgnd.csv");
		int n = 0;
		try (PrintWriter w = new PrintWriter(out, "UTF-8")) {
			w.println("address,local,function,fall_from,prev_mnemonic,flow_refs,data_refs,zero_run,next_mnemonic");
			InstructionIterator it = listing.getInstructions(true);
			while (it.hasNext()) {
				Instruction in = it.next();
				if (!in.getMnemonicString().equalsIgnoreCase("BGND")) continue;
				Address a = in.getAddress();
				Function f = getFunctionContaining(a);
				Address from = in.getFallFrom();
				Instruction prev = from == null ? listing.getInstructionBefore(a) : listing.getInstructionAt(from);
				StringBuilder flow = new StringBuilder(), data = new StringBuilder();
				for (Reference r : currentProgram.getReferenceManager().getReferencesTo(a)) {
					String s = String.format("%06X ", r.getFromAddress().getOffset());
					if (r.getReferenceType().isFlow()) flow.append(s);
					else data.append(s);
				}
				int run = 0;
				Address x = a;
				while (run < 4096 && mem.contains(x) && mem.getByte(x) == 0) {
					run++;
					x = x.next();
				}
				Instruction next = listing.getInstructionAfter(a);
				boolean adjacent = next != null && next.getAddress().equals(in.getMaxAddress().next());
				w.printf("%06X,%s,%s,%s,%s,%s,%s,%d,%s%n", a.getOffset(), SpasPaths.local(a.getOffset()),
					f == null ? "" : f.getName() + "@" + f.getEntryPoint(),
					from == null ? "" : String.format("%06X", from.getOffset()),
					prev == null ? "" : prev.getMnemonicString(), flow.toString().trim(), data.toString().trim(), run,
					adjacent ? next.getMnemonicString() : "");
				n++;
			}
		}
		println("BGND " + n + " -> " + out);
	}
}

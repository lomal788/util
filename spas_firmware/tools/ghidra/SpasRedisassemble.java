// 잘못 디코드된 명령 구간을 지우고 실행에서 확인한 시작 주소부터 다시 디스어셈블한다.
// 인자: <결과 csv> <시작>-<끝>:<진입>[,<진입>...] ...   (16진 글로벌 주소)
// 예: build/ghidra_redisassemble.csv 7FC4A7-7FC4AF:7FC4A7
// 구간 안 명령·데이터를 지우고(참조·주석은 둔다) 진입 주소들을 차례로 디스어셈블한다. 결과: 구간, 진입, 결과, 지운 단위.
//@category SPAS
import java.io.File;
import java.io.PrintWriter;

import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.listing.CodeUnit;
import ghidra.program.model.listing.Listing;

public class SpasRedisassemble extends GhidraScript {
	@Override
	protected void run() throws Exception {
		String[] args = getScriptArgs();
		AddressSpace sp = currentProgram.getAddressFactory().getDefaultAddressSpace();
		Listing listing = currentProgram.getListing();
		long before = listing.getNumInstructions();
		try (PrintWriter out = new PrintWriter(new File(args[0]), "UTF-8")) {
			out.println("range,entry,result,cleared");
			for (int i = 1; i < args.length; i++) {
				String[] re = args[i].split(":");
				String[] se = re[0].split("-");
				Address s = sp.getAddress(Long.parseLong(se[0], 16));
				Address e = sp.getAddress(Long.parseLong(se[1], 16));
				StringBuilder cleared = new StringBuilder();
				// 구간에 걸친 단위(구간 앞에서 시작해 들어오는 것 포함)를 모두 지운다
				Address cs = s, ce = e;
				CodeUnit first = listing.getCodeUnitContaining(s);
				if (first != null && first.getMinAddress().compareTo(cs) < 0) cs = first.getMinAddress();
				CodeUnit last = listing.getCodeUnitContaining(e);
				if (last != null && last.getMaxAddress().compareTo(ce) > 0) ce = last.getMaxAddress();
				for (CodeUnit cu : listing.getCodeUnits(new ghidra.program.model.address.AddressSet(cs, ce), true)) {
					if (cu instanceof ghidra.program.model.listing.Instruction || ((ghidra.program.model.listing.Data) cu).isDefined())
						cleared.append(String.format("%06X ", cu.getMinAddress().getOffset()));
				}
				listing.clearCodeUnits(cs, ce, false);
				for (String en : re[1].split(",")) {
					Address a = sp.getAddress(Long.parseLong(en, 16));
					new DisassembleCommand(a, null, true).applyTo(currentProgram, monitor);
					String r = listing.getInstructionAt(a) != null ? "disassembled" : "failed";
					out.println(re[0] + "," + en + "," + r + "," + cleared.toString().trim());
					println("redisassemble " + re[0] + " entry " + en + ": " + r + ", cleared " + cleared.toString().trim());
				}
			}
		}
		println("redisassemble: instructions " + before + " -> " + listing.getNumInstructions());
	}
}

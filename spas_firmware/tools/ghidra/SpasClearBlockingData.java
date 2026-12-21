// 분기표 도착지의 흐름을 막는 분석기 데이터를 지우고 도착지를 디스어셈블한다.
// 인자: <결과 csv> <도착지> [<도착지> ...]   글로벌 16진수 주소
// 도착지부터 명령을 따라가다 정의된 데이터를 만나면, 그 데이터의 이름이 사용자 정의(USER_DEFINED, IMPORTED)가 아닐 때만
// 지운다(Ghidra 분석기가 만든 switchdataD_ 등). 사용자 정의 데이터를 만나면 멈추고 남긴다. 도착지마다 최대 20번.
//@category SPAS
import java.io.File;
import java.io.PrintWriter;

import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.script.GhidraScript;
import ghidra.app.util.PseudoDisassembler;
import ghidra.app.util.PseudoDisassemblerContext;
import ghidra.app.util.PseudoInstruction;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.Listing;
import ghidra.program.model.symbol.FlowType;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;

public class SpasClearBlockingData extends GhidraScript {

	@Override
	protected void run() throws Exception {
		String[] args = getScriptArgs();
		Listing listing = currentProgram.getListing();
		PseudoDisassembler pd = new PseudoDisassembler(currentProgram);
		long before = listing.getNumInstructions();
		try (PrintWriter out = new PrintWriter(new File(args[0]), "UTF-8")) {
			out.println("target,cleared,result");
			for (int i = 1; i < args.length; i++) {
				long t = Long.parseLong(args[i], 16);
				StringBuilder cleared = new StringBuilder();
				String result = "unknown";
				for (int round = 0; round < 20; round++) {
					Address cur = toAddr(t);
					Data block = null;
					String stop = null;
					for (int k = 0; k < 400; k++) {
						if (listing.getInstructionAt(cur) != null) { stop = "joins code"; break; }
						Data d = listing.getDefinedDataContaining(cur);
						if (d != null) { block = d; break; }
						PseudoInstruction pi;
						try { pi = pd.disassemble(cur, new PseudoDisassemblerContext(currentProgram.getProgramContext()), false); }
						catch (Exception ex) { pi = null; }
						if (pi == null) { stop = "invalid at " + cur; break; }
						FlowType ft = pi.getFlowType();
						if (ft.isTerminal() || (ft.isJump() && !ft.isConditional())) { stop = "ends"; break; }
						cur = pi.getMaxAddress().add(1);
					}
					if (block == null) { result = stop == null ? "too long" : stop; break; }
					Symbol s = currentProgram.getSymbolTable().getPrimarySymbol(block.getMinAddress());
					if (s != null && (s.getSource() == SourceType.USER_DEFINED || s.getSource() == SourceType.IMPORTED)) {
						result = "user data " + s.getName() + " at " + block.getMinAddress();
						break;
					}
					cleared.append(String.format("%s(%s) ", block.getMinAddress(), s == null ? "-" : s.getName()));
					listing.clearCodeUnits(block.getMinAddress(), block.getMaxAddress(), false);
					if (s != null) s.delete();
				}
				if (!result.startsWith("user data") && listing.getInstructionAt(toAddr(t)) == null) {
					new DisassembleCommand(toAddr(t), null, true).applyTo(currentProgram, monitor);
					result += listing.getInstructionAt(toAddr(t)) != null ? "; disassembled" : "; disassembly failed";
				}
				out.printf("%06X,%s,%s%n", t, cleared.toString().trim(), result);
			}
		}
		println("clear blocking data: instructions " + before + " -> " + listing.getNumInstructions());
	}
}

// Ghidra 가 디스어셈블한 명령 목록을 build/insns.csv 로 내보낸다(에뮬레이터 디코더 대조용).
// 열: address(글로벌 16진수), len, flow(0 = 다음 명령으로만 진행, 1 = 분기·호출·복귀 등),
//     targets(정적 분기 대상, 공백 구분 16진수; 간접이면 빈칸), mnemonic
// 인자(선택): 0 = 출력 경로
//@category SPAS
import java.io.File;
import java.io.PrintWriter;
import java.nio.charset.StandardCharsets;

import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.symbol.FlowType;

public class SpasExportInsns extends GhidraScript {

	@Override
	protected void run() throws Exception {
		String[] args = getScriptArgs();
		File out = args.length > 0 ? new File(args[0]) : new File(SpasPaths.root(this), "build/insns.csv");
		out.getParentFile().mkdirs();
		int n = 0;
		try (PrintWriter w = new PrintWriter(out, StandardCharsets.UTF_8)) {
			w.println("address,len,flow,targets,mnemonic");
			InstructionIterator it = currentProgram.getListing().getInstructions(true);
			while (it.hasNext()) {
				monitor.checkCancelled();
				Instruction ins = it.next();
				FlowType ft = ins.getFlowType();
				int flow = ft.isFallthrough() && !ft.isCall() && !ft.isJump() && !ft.isTerminal() ? 0 : 1;
				StringBuilder t = new StringBuilder();
				for (ghidra.program.model.address.Address a : ins.getFlows()) {
					if (t.length() > 0) t.append(' ');
					t.append(String.format("%06X", a.getOffset()));
				}
				w.printf("%06X,%d,%d,%s,%s%n", ins.getAddress().getOffset(), ins.getLength(), flow, t, ins.getMnemonicString());
				n++;
			}
			w.println("# complete " + n + " instructions");
		}
		println("SpasExportInsns.java> " + n + " instructions -> " + out);
	}
}

// SPAS 96880-A7000 (MC9S12XEQ384) Ghidra 초기 설정. analyzeHeadless 의 -preScript 로 실행한다.
//  - 메모리 맵: 레지스터, RAM, D-Flash, EEE RAM, P-Flash 페이지(E0~E7, F0~FF)를 24비트 글로벌 주소로 배치하고,
//    페이지가 고정된 로컬 창(0x0C00, 0x1000, 0x2000, 0x4000, 0xC000)은 글로벌 원본의 미러로 둔다
//  - 페이지 레지스터 문맥값: 페이지 창(0x8000~0xBFFF) 참조가 올바른 글로벌 주소로 풀리도록 PPAGE 등을 지정
//  - Cosmic CXS12X 호출 규약: cosmic_s12x.xml 의 프로토타입을 스펙 확장으로 등록, 기본 평가 모델은 __cosmic_far
//  - 벡터 테이블: 0x7FFF10~0x7FFFFF 의 각 벡터에 라벨과 진입점 생성
//@category SPAS
import java.io.File;
import java.io.FileInputStream;
import java.io.InputStream;
import java.math.BigInteger;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.List;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

import ghidra.app.script.GhidraScript;
import ghidra.program.database.SpecExtension;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.data.WordDataType;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.ProgramContext;
import ghidra.program.database.mem.FileBytes;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.RefType;
import ghidra.program.model.symbol.SourceType;

public class SpasSetup extends GhidraScript {

	static final long PFLASH_SIZE = 0x60000;
	static final long DFLASH_SIZE = 0x8000;

	AddressSpace space;

	Address a(long v) {
		return space.getAddress(v);
	}

	/** P-Flash 페이지 번호 → 글로벌 시작 주소 (0x400000 | page << 14) */
	static long pageBase(int page) {
		return 0x400000L | ((long) page << 14);
	}

	/** P-Flash.bin 안에서의 페이지 오프셋 */
	static long fileOffset(int page) {
		return page >= 0xF0 ? 0x20000L + (page - 0xF0) * 0x4000L : (page - 0xE0) * 0x4000L;
	}

	/** CPU 로컬 주소 (고정 창 0x4000~0x7FFF=FD, 0xC000~0xFFFF=FF) → 글로벌 */
	static long fixedToGlobal(int local) {
		if (local >= 0xC000) return pageBase(0xFF) | (local & 0x3FFF);
		if (local >= 0x4000 && local < 0x8000) return pageBase(0xFD) | (local & 0x3FFF);
		return -1;
	}

	@Override
	protected void run() throws Exception {
		space = currentProgram.getAddressFactory().getDefaultAddressSpace();
		File root = findRoot();
		println("SPAS root: " + root);
		buildMemory(root);
		setPageContext();
		installCallingConventions(new File(getSourceFile().getParentFile().getFile(false), "cosmic_s12x.xml"));
		markVectors();
	}

	/** 스크립트 위치(tools/ghidra) 에서 두 단계 위가 spas_firmware */
	File findRoot() {
		File dir = getSourceFile().getParentFile().getFile(false);
		return dir.getParentFile().getParentFile();
	}

	void buildMemory(File root) throws Exception {
		Memory mem = currentProgram.getMemory();
		for (MemoryBlock b : mem.getBlocks()) {
			mem.removeBlock(b, monitor);
		}
		FileBytes pf = null;
		for (FileBytes fb : mem.getAllFileBytes()) {
			if (fb.getSize() == PFLASH_SIZE) pf = fb;
		}
		if (pf == null) {
			pf = createFileBytes(new File(root, "org/P-Flash.bin"), PFLASH_SIZE);
		}
		FileBytes df = createFileBytes(new File(root, "org/D-Flash.bin"), DFLASH_SIZE);

		// I/O 레지스터는 volatile 로 둔다. 단 페이지 레지스터(GPAGE 0x10 ~ EPAGE 0x17, Ghidra 의 PPAGE 0x30)는
		// 언어 정의가 스택·인덱스 접근마다 읽기 때문에, volatile 이면 디컴파일 결과가 그 읽기로 뒤덮인다.
		long[][] regRanges = { { 0x0000, 0x0010, 1 }, { 0x0010, 0x0018, 0 }, { 0x0018, 0x0030, 1 },
			{ 0x0030, 0x0031, 0 }, { 0x0031, 0x0800, 1 } };
		for (long[] r : regRanges) {
			String name = r[2] == 1 ? String.format("REGS_%04X", r[0]) : (r[0] == 0x10 ? "MMC" : "PPAGE_GHIDRA");
			MemoryBlock regs = mem.createUninitializedBlock(name, a(r[0]), r[1] - r[0], false);
			regs.setPermissions(true, true, false);
			regs.setVolatile(r[2] == 1);
			regs.setComment(r[2] == 1 ? "I/O registers"
					: r[0] == 0x10 ? "MMC: GPAGE DIRECT - MMCCTL1 - PPAGE RPAGE EPAGE (S12XE)"
							: "PPAGE as modeled by Ghidra HCS12X language (S12XE PPAGE is 0x0015)");
		}

		// MC9S12XEQ384: RAM 24KB = 글로벌 0x0FA000~0x0FFFFF (RPAGE FA~FF)
		MemoryBlock ram = mem.createUninitializedBlock("RAM", a(0x0FA000), 0x6000, false);
		ram.setPermissions(true, true, false);
		ram.setComment("RAM 24KB, local 0x1000-0x1FFF=RPAGE window, 0x2000-0x3FFF=RPAGE FE/FF");

		MemoryBlock dflash = mem.createInitializedBlock("DFLASH", a(0x100000), df, 0, DFLASH_SIZE, false);
		dflash.setPermissions(true, false, false);
		dflash.setComment("D-Flash 32KB (org/D-Flash.bin)");

		MemoryBlock eee = mem.createUninitializedBlock("EEE_RAM", a(0x13F000), 0x1000, false);
		eee.setPermissions(true, true, false);
		eee.setComment("EEE buffer RAM 4KB, local 0x0800-0x0BFF=EPAGE window, 0x0C00-0x0FFF=EPAGE FF");

		List<Integer> pages = pflashPages();
		for (int pg : pages) {
			String name = String.format("PF_%02X", pg);
			MemoryBlock b = mem.createInitializedBlock(name, a(pageBase(pg)), pf, fileOffset(pg), 0x4000, false);
			b.setPermissions(true, false, true);
			String win = pg == 0xFD ? "fixed local 0x4000-0x7FFF"
					: pg == 0xFF ? "fixed local 0xC000-0xFFFF" : "PPAGE window 0x8000-0xBFFF";
			b.setComment(String.format("P-Flash page %02X, file +0x%05X, %s", pg, fileOffset(pg), win));
		}

		// 로컬 주소 미러. Ghidra 의 포인터는 16비트라서 포인터 계산 결과가 로컬 주소(예: 0x7460)로 남는다.
		// 페이지가 고정된 창만 글로벌 원본으로 바이트 매핑한다. 이 글로벌 범위는 이 칩에서 비어 있다.
		// 0x8000~0xBFFF(PPAGE 창)와 0x0800~0x0BFF(EPAGE 창)는 페이지에 따라 달라지므로 미러를 만들지 않는다.
		long[][] mirrors = { { 0x0C00, 0x13FC00, 0x0400 }, // EPAGE FF
			{ 0x1000, 0x0FD000, 0x1000 }, // RPAGE 창, 시작 코드가 RPAGE=FD
			{ 0x2000, 0x0FE000, 0x2000 }, // RPAGE FE, FF
			{ 0x4000, pageBase(0xFD), 0x4000 }, // P-Flash FD
			{ 0xC000, pageBase(0xFF), 0x4000 } }; // P-Flash FF (벡터 포함)
		for (long[] m : mirrors) {
			MemoryBlock b = mem.createByteMappedBlock(String.format("LOCAL_%04X", m[0]), a(m[0]), a(m[1]), m[2], false);
			MemoryBlock src = mem.getBlock(a(m[1]));
			b.setPermissions(true, src.isWrite(), false);
			b.setComment(String.format("local 0x%04X mirror of global 0x%06X", m[0], m[1]));
		}
		println("memory blocks: " + mem.getBlocks().length);
	}

	static List<Integer> pflashPages() {
		List<Integer> pages = new ArrayList<>();
		for (int pg = 0xE0; pg <= 0xE7; pg++) pages.add(pg);
		for (int pg = 0xF0; pg <= 0xFF; pg++) pages.add(pg);
		return pages;
	}

	FileBytes createFileBytes(File f, long expected) throws Exception {
		if (f.length() != expected) {
			throw new IllegalStateException(f + " size " + f.length() + " != " + expected);
		}
		try (InputStream in = new FileInputStream(f)) {
			return currentProgram.getMemory().createFileBytes(f.getName(), 0, expected, in, monitor);
		}
	}

	/**
	 * 페이지 창 참조 해석용 문맥값.
	 * PPAGE: 각 페이지 블록은 자기 페이지 번호. 고정 페이지 FD/FF 는 호출자에 따라 달라지므로 지정하지 않는다.
	 * RPAGE=FD, EPAGE=FE: 시작 코드에서 RPAGE=FD 로 두고, EPAGE 는 리셋값 FE 그대로 쓴다.
	 * GPAGE=7F: 시작 코드가 main 진입 직전에 설정한다.
	 */
	void setPageContext() throws Exception {
		ProgramContext ctx = currentProgram.getProgramContext();
		Register ppage = currentProgram.getRegister("PPAGE");
		Register rpage = currentProgram.getRegister("RPAGE");
		Register epage = currentProgram.getRegister("EPAGE");
		Register gpage = currentProgram.getRegister("GPAGE");
		for (int pg : pflashPages()) {
			Address s = a(pageBase(pg));
			Address e = a(pageBase(pg) + 0x3FFF);
			if (pg != 0xFD && pg != 0xFF) {
				ctx.setValue(ppage, s, e, BigInteger.valueOf(pg));
			}
			ctx.setValue(rpage, s, e, BigInteger.valueOf(0xFD));
			ctx.setValue(epage, s, e, BigInteger.valueOf(0xFE));
			ctx.setValue(gpage, s, e, BigInteger.valueOf(0x7F));
		}
	}

	/** 함수의 호출 규약이 정해지지 않았을 때 디컴파일러가 쓰는 모델. 대부분이 CALL/RTC 함수다. */
	static final String EVAL_MODEL = "__cosmic_far";

	/** cosmic_s12x.xml 의 최상위 <prototype> 을 하나씩 스펙 확장으로 등록 */
	void installCallingConventions(File xml) throws Exception {
		String text = new String(Files.readAllBytes(xml.toPath()), StandardCharsets.UTF_8)
				.replaceAll("(?s)<!--.*?-->", "");
		Matcher m = Pattern.compile("<prototype\\b.*?</prototype>", Pattern.DOTALL).matcher(text);
		SpecExtension ext = new SpecExtension(currentProgram);
		while (m.find()) {
			String doc = m.group();
			ext.addReplaceCompilerSpecExtension(doc, monitor);
			Matcher n = Pattern.compile("name=\"([^\"]+)\"").matcher(doc);
			n.find();
			println("spec extension: prototype " + n.group(1));
		}
		currentProgram.getOptions("Decompiler").setString("Prototype Evaluation", EVAL_MODEL);
		println("Prototype Evaluation = " + EVAL_MODEL);
	}

	/** 벡터 라벨은 출처를 ANALYSIS 로 둬서 config/symbols.csv 로 내보내지 않는다(이름을 바꾸면 내보내진다) */
	void markVectors() throws Exception {
		Address resetSlot = a(0x7FFFFE);
		int reset = currentProgram.getMemory().getShort(resetSlot) & 0xFFFF;
		for (long slot = 0x7FFF10; slot <= 0x7FFFFE; slot += 2) {
			Address sa = a(slot);
			int local = currentProgram.getMemory().getShort(sa) & 0xFFFF;
			String vname = String.format("vec_%04X", slot & 0xFFFF);
			clearListing(sa, sa.add(1));
			createData(sa, WordDataType.dataType);
			createLabel(sa, vname, true, SourceType.ANALYSIS);
			long g = fixedToGlobal(local);
			if (g < 0) continue;
			Address target = a(g);
			currentProgram.getReferenceManager().addMemoryReference(sa, target, RefType.DATA, SourceType.ANALYSIS, 0);
			String fname = local == reset ? "_stext" : String.format("isr_%04X", local);
			if (getSymbolAt(target) == null || !getSymbolAt(target).getName().equals(fname)) {
				createLabel(target, fname, true, SourceType.ANALYSIS);
			}
			currentProgram.getSymbolTable().addExternalEntryPoint(target);
		}
		createLabel(resetSlot, "vec_reset", true, SourceType.ANALYSIS);
	}
}
